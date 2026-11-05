// PonPort.cpp - LLVM pass plugin that turns the reconstruction's i386-pc-windows-msvc
// IR (MSVC ABI: vtable slots, mangled names, layouts exactly as validated) into
// wasm32 IR for the port (docs/PORTING.md, tools/build_port.py).
//
//   opt --load-pass-plugin=PonPort.dylib -passes=pon-dump  in.bc   (PON_DUMP=out.tsv)
//   opt --load-pass-plugin=PonPort.dylib -passes=pon-port  in.bc   (PON_BIND=bind.tsv)
//
// pon-dump lists every global value with the COFF symbol name the i386 back end
// would give it (LLVM's Mangler: `_f`, `_f@8`, `@f@8`, `?f@@...`), so that
// tools/build_port.py can bind it through tools/emu/symbols.py like link_xbe.py.
//
// pon-port applies the bindings (one line per IR name: name<TAB>action<TAB>...):
//   data   ADDR            original global: every use becomes the constant ADDR,
//                          the definition (if any) is dropped (the XBE supplies it)
//   func   ADDR            defined function at original address ADDR: non-call uses
//                          become ADDR; exported as pon_XXXXXXXX so the elem segment
//                          puts it in the table at index ADDR
//   alias  NAME [ADDR]     declaration of a function defined under another name
//   import MOD NAME        host function (wasm import MOD.NAME)
//   drop                   delete (PON_REF records, ...)
// and then makes the module a wasm32 module: C calling convention everywhere,
// no inreg/inalloca, empty inline-asm barriers become identities, `call __ftol2`
// becomes fptosi, x86 SSE intrinsics become calls to pon_x86_* (port/libc),
// COFF sections/comdat kinds/DLL storage removed, wasm32 triple and data layout.
#include "llvm/IR/Constants.h"
#include "llvm/IR/DataLayout.h"
#include "llvm/IR/Dominators.h"
#include "llvm/IR/MDBuilder.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/InlineAsm.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/IntrinsicInst.h"
#include "llvm/IR/Mangler.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/PassManager.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Plugins/PassPlugin.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Transforms/Utils/BasicBlockUtils.h"

#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace llvm;

namespace {

const char* kWasmTriple = "wasm32-unknown-unknown";
const char* kWasmLayout = "e-m:e-p:32:32-p10:8:8-p20:8:8-i64:64-i128:128-n32:64-S128-ni:1:10:20";

std::string coffName(const GlobalValue& gv, Mangler& mang) {
    std::string s;
    raw_string_ostream os(s);
    mang.getNameWithPrefix(os, &gv, false);
    return os.str();
}

const char* kindOf(const GlobalValue& gv) {
    if (isa<Function>(gv)) return "F";
    if (isa<GlobalVariable>(gv)) return "V";
    if (isa<GlobalAlias>(gv)) return "A";
    return "?";
}

bool isCallee(const Use& u) {
    if (auto* cb = dyn_cast<CallBase>(u.getUser())) return cb->isCallee(&u);
    return false;
}

// Uses of `gv` that are not the callee of a call (address taken / data references).
bool hasNonCallUse(const GlobalValue& gv) {
    for (const Use& u : gv.uses())
        if (!isCallee(u)) return true;
    return false;
}

// ---------------------------------------------------------------------------
struct PonDump : PassInfoMixin<PonDump> {
    PreservedAnalyses run(Module& m, ModuleAnalysisManager&) {
        const char* path = getenv("PON_DUMP");
        if (!path) report_fatal_error("pon-dump: set PON_DUMP");
        std::error_code ec;
        raw_fd_ostream out(path, ec, sys::fs::OF_Text);
        if (ec) report_fatal_error(Twine("pon-dump: ") + ec.message());
        Mangler mang;
        auto dump = [&](const GlobalValue& gv) {
            if (gv.getName().starts_with("llvm.")) return;
            std::string sec;
            if (auto* go = dyn_cast<GlobalObject>(&gv)) sec = go->getSection().str();
            unsigned cc = 0;
            if (auto* f = dyn_cast<Function>(&gv)) cc = f->getCallingConv();
            out << gv.getName() << '\t' << coffName(gv, mang) << '\t' << kindOf(gv) << '\t'
                << (gv.isDeclaration() ? "decl" : "def") << '\t' << (unsigned)gv.getLinkage() << '\t'
                << sec << '\t' << cc << '\t' << (hasNonCallUse(gv) ? 1 : 0) << '\t'
                << (gv.use_empty() ? 0 : 1) << '\n';
        };
        for (auto& f : m.functions()) dump(f);
        for (auto& g : m.globals()) dump(g);
        for (auto& a : m.aliases()) dump(a);
        return PreservedAnalyses::all();
    }
};

// ---------------------------------------------------------------------------
struct Binding {
    std::string action;
    std::vector<std::string> args;
};

std::map<std::string, Binding> readBindings(const char* path) {
    auto buf = MemoryBuffer::getFile(path);
    if (!buf) report_fatal_error(Twine("pon-port: cannot read ") + path);
    std::map<std::string, Binding> out;
    StringRef text = (*buf)->getBuffer();
    while (!text.empty()) {
        auto [line, rest] = text.split('\n');
        text = rest;
        if (line.empty() || line.starts_with("#")) continue;
        SmallVector<StringRef, 6> f;
        line.split(f, '\t');
        Binding b;
        b.action = f.size() > 1 ? f[1].str() : "";
        for (size_t i = 2; i < f.size(); i++) b.args.push_back(f[i].str());
        out[f[0].str()] = b;
    }
    return out;
}

uint32_t parseAddr(const std::string& s) { return (uint32_t)std::stoul(s, nullptr, 16); }

Constant* addrConst(Module& m, uint32_t a, Type* ptrTy) {
    return ConstantExpr::getIntToPtr(ConstantInt::get(Type::getInt32Ty(m.getContext()), a), ptrTy);
}

// Remove `gv` from llvm.used / llvm.compiler.used.
void removeFromUsed(Module& m, const std::set<GlobalValue*>& gone) {
    for (const char* name : {"llvm.used", "llvm.compiler.used"}) {
        GlobalVariable* used = m.getGlobalVariable(name);
        if (!used || !used->hasInitializer()) continue;
        auto* arr = dyn_cast<ConstantArray>(used->getInitializer());
        std::vector<Constant*> keep;
        if (arr)
            for (auto& op : arr->operands()) {
                auto* c = cast<Constant>(op.get());
                auto* gv = dyn_cast<GlobalValue>(c->stripPointerCasts());
                if (gv && gone.count(gv)) continue;
                keep.push_back(c);
            }
        Type* elt = PointerType::getUnqual(m.getContext());
        used->eraseFromParent();
        if (!keep.empty()) {
            auto* at = ArrayType::get(elt, keep.size());
            auto* nu = new GlobalVariable(m, at, false, GlobalValue::AppendingLinkage,
                                          ConstantArray::get(at, keep), name);
            nu->setSection("llvm.metadata");
        }
    }
}

// Replace non-call uses of `f` with `c`.
void replaceNonCallUses(Function* f, Constant* c) {
    SmallVector<Use*, 16> uses;
    for (Use& u : f->uses())
        if (!isCallee(u)) uses.push_back(&u);
    for (Use* u : uses) {
        User* user = u->getUser();
        if (auto* cst = dyn_cast<Constant>(user); cst && !isa<GlobalValue>(cst)) {
            cst->handleOperandChange(f, c);
        } else {
            u->set(c);
        }
    }
}

// Empty-template inline asm (register/compiler barriers that steer the i386
// code generator) becomes the identity; `call __ftol2` becomes fptosi.
bool rewriteInlineAsm(CallInst* ci) {
    auto* ia = dyn_cast<InlineAsm>(ci->getCalledOperand());
    if (!ia) return false;
    StringRef text = StringRef(ia->getAsmString()).trim();
    IRBuilder<> b(ci);
    Type* rt = ci->getType();
    if (text == "call __ftol2") {
        Value* v = ci->getArgOperand(0);
        if (!v->getType()->isDoubleTy()) v = b.CreateFPExt(v, b.getDoubleTy());
        ci->replaceAllUsesWith(b.CreateFPToSI(v, rt));
        ci->eraseFromParent();
        return true;
    }
    if (!text.empty()) report_fatal_error(Twine("pon-port: inline asm not handled: ") + text + " in " +
                                          ci->getFunction()->getName());
    if (rt->isVoidTy()) {
        ci->eraseFromParent();
        return true;
    }
    // Outputs are tied to inputs: output k <-> the input constraint "k".
    InlineAsm::ConstraintInfoVector cons = ia->ParseConstraints();
    std::vector<int> outputs;          // constraint index of each output
    std::map<int, Value*> tied;        // output number -> input value
    unsigned argNo = 0;
    int outNo = 0;
    for (auto& c : cons) {
        if (c.Type == InlineAsm::isOutput) {
            outputs.push_back(outNo++);
        } else if (c.Type == InlineAsm::isInput) {
            Value* v = ci->getArgOperand(argNo++);
            if (!c.Codes.empty() && !c.Codes[0].empty() && isdigit((unsigned char)c.Codes[0][0]))
                tied[std::stoi(c.Codes[0])] = v;
        }
    }
    Value* result = nullptr;
    if (auto* st = dyn_cast<StructType>(rt)) {
        result = PoisonValue::get(st);
        for (unsigned k = 0; k < st->getNumElements(); k++) {
            if (!tied.count(k)) report_fatal_error("pon-port: untied asm output");
            result = b.CreateInsertValue(result, tied[k], k);
        }
    } else {
        if (!tied.count(0)) report_fatal_error("pon-port: untied asm output");
        result = tied[0];
    }
    ci->replaceAllUsesWith(result);
    ci->eraseFromParent();
    return true;
}


// x86 tolerated calls whose declaration differs from the callee's definition
// (arguments on the stack, result in EAX/ST0); wasm does not. Convert a value
// to the type the other side expects, as the bits on the x86 stack would be.
Value* coerce(IRBuilder<>& b, Value* v, Type* to) {
    Type* from = v->getType();
    if (from == to) return v;
    const DataLayout& dl = b.GetInsertBlock()->getModule()->getDataLayout();
    if (from->isPointerTy() && to->isIntegerTy()) return b.CreateZExtOrTrunc(b.CreatePtrToInt(v, b.getInt32Ty()), to);
    if (from->isIntegerTy() && to->isPointerTy()) return b.CreateIntToPtr(b.CreateZExtOrTrunc(v, b.getInt32Ty()), to);
    if (from->isIntegerTy() && to->isIntegerTy()) return b.CreateZExtOrTrunc(v, to);
    if (from->isFloatingPointTy() && to->isFloatingPointTy()) return b.CreateFPCast(v, to);
    TypeSize fs = dl.getTypeSizeInBits(from), ts = dl.getTypeSizeInBits(to);
    if (fs == ts && (from->isFloatingPointTy() || from->isIntegerTy() || from->isPointerTy()) &&
        (to->isFloatingPointTy() || to->isIntegerTy() || to->isPointerTy())) {
        if (from->isPointerTy()) v = b.CreatePtrToInt(v, b.getInt32Ty());
        if (to->isPointerTy()) return b.CreateIntToPtr(b.CreateBitCast(v, b.getInt32Ty()), to);
        return b.CreateBitCast(v, to);
    }
    if (from->isFloatingPointTy() && to->isIntegerTy()) {   // e.g. double pushed, i32 read: low word
        Value* bits = b.CreateBitCast(v, b.getIntNTy(fs));
        return b.CreateZExtOrTrunc(bits, to);
    }
    if (from->isIntegerTy() && to->isFloatingPointTy()) {
        Value* bits = b.CreateZExtOrTrunc(v, b.getIntNTy(ts));
        return b.CreateBitCast(bits, to);
    }
    return Constant::getNullValue(to);
}

// Direct calls with another function type than the callee's: call the callee
// with its own type. Returns the number of calls adapted (each logged).
//
// ccShift: direct calls whose x86 calling convention differed from the callee's
// (recorded before the conventions are erased). -1: the call was thiscall and the
// callee is not (x86 ignored ECX: the callee's first parameter is the call's
// second argument); +1: the callee is thiscall and the call is not (ECX held
// whatever it held: the callee's `this` is 0).
unsigned adaptCalls(Module& m, raw_ostream* log, const DenseMap<CallInst*, int>& ccShift) {
    std::vector<CallInst*> todo;
    for (auto& f : m.functions())
        for (auto& bb : f)
            for (auto& inst : bb)
                if (auto* ci = dyn_cast<CallInst>(&inst))
                    if (auto* callee = dyn_cast<Function>(ci->getCalledOperand()->stripPointerCasts()))
                        if (!callee->isIntrinsic() &&
                            (ci->getFunctionType() != callee->getFunctionType() || ccShift.count(ci)))
                            todo.push_back(ci);
    for (CallInst* ci : todo) {
        auto* callee = cast<Function>(ci->getCalledOperand()->stripPointerCasts());
        FunctionType* ft = callee->getFunctionType();
        IRBuilder<> b(ci);
        std::vector<Value*> given(ci->arg_begin(), ci->arg_end());
        auto sh = ccShift.find(ci);
        if (sh != ccShift.end() && sh->second < 0 && !given.empty()) given.erase(given.begin());
        if (sh != ccShift.end() && sh->second > 0) given.insert(given.begin(), nullptr);
        std::vector<Value*> args;
        for (unsigned i = 0; i < ft->getNumParams(); i++) {
            Type* pt = ft->getParamType(i);
            args.push_back(i < given.size() && given[i] ? coerce(b, given[i], pt) : Constant::getNullValue(pt));
        }
        if (ft->isVarArg())
            for (unsigned i = ft->getNumParams(); i < given.size(); i++)
                if (given[i]) args.push_back(given[i]);
        CallInst* nc = b.CreateCall(ft, callee, args);
        nc->setCallingConv(ci->getCallingConv());
        Type* rt = ci->getType();
        if (!rt->isVoidTy()) {
            Value* r = ft->getReturnType()->isVoidTy() ? Constant::getNullValue(rt) : coerce(b, nc, rt);
            ci->replaceAllUsesWith(r);
        }
        if (log) {
            std::string a, c;
            raw_string_ostream as(a), cs(c);
            ci->getFunctionType()->print(as);
            ft->print(cs);
            *log << ci->getFunction()->getName() << "\t" << callee->getName() << "\tcall " << as.str() << "\tdef "
                 << cs.str();
            if (sh != ccShift.end()) *log << (sh->second < 0 ? "\tthiscall call, ECX dropped" : "\tthiscall callee, this = 0");
            *log << "\n";
        }
        ci->eraseFromParent();
    }
    return todo.size();
}

// MSVC on x86 returns the hidden result pointer of a function that returns a
// structure by value (the IR's `sret` parameter) in EAX, and game code relies on
// it: declarations such as `Mat4* GameMatrixToHavok(Mat4* result, const Mat4*)`
// call definitions written as `Mat4 GameToHavokMatrix(const Mat4*)`, and virtual
// calls test `getClosestPoint(...)->m_bool` through the returned pointer. In
// wasm a `void` function returns nothing (the call adapter would give the caller
// NULL), so every function defined here with an `sret` parameter and no result
// is rewritten to return that parameter, and every indirect call with such a
// type expects it (direct calls with other types are adapted by adaptCalls).
// Declarations stay as they are: imports and port/libc keep their C types.
unsigned sretReturns(Module& m, raw_ostream* log) {
    LLVMContext& ctx = m.getContext();
    Type* ptrTy = PointerType::getUnqual(ctx);
    auto sretIndex = [](const AttributeList& al, unsigned n) -> int {
        for (unsigned i = 0; i < n; i++)
            if (al.hasParamAttr(i, Attribute::StructRet)) return (int)i;
        return -1;
    };
    std::vector<Function*> todo;
    for (auto& f : m.functions())
        if (!f.isDeclaration() && !f.isIntrinsic() && !f.isVarArg() && f.getReturnType()->isVoidTy() &&
            sretIndex(f.getAttributes(), f.arg_size()) >= 0)
            todo.push_back(&f);
    for (Function* f : todo) {
        int si = sretIndex(f->getAttributes(), f->arg_size());
        FunctionType* ot = f->getFunctionType();
        FunctionType* nt = FunctionType::get(ptrTy, ot->params(), false);
        Function* nf = Function::Create(nt, f->getLinkage(), f->getAddressSpace(), "", &m);
        nf->copyAttributesFrom(f);
        nf->setComdat(f->getComdat());
        SmallVector<std::pair<unsigned, MDNode*>, 4> mds;
        f->getAllMetadata(mds);
        for (auto& [k, md] : mds) nf->setMetadata(k, md);
        nf->takeName(f);
        nf->splice(nf->begin(), f);
        for (unsigned i = 0; i < f->arg_size(); i++) {
            Argument* oa = f->getArg(i);
            Argument* na = nf->getArg(i);
            oa->replaceAllUsesWith(na);
            na->takeName(oa);
        }
        nf->removeParamAttr(si, Attribute::StructRet);   // the verifier wants sret functions void
        Value* sret = nf->getArg(si);
        for (auto& bb : *nf)
            if (auto* ri = dyn_cast<ReturnInst>(bb.getTerminator()); ri && !ri->getReturnValue()) {
                ReturnInst::Create(ctx, sret, ri->getIterator());
                ri->eraseFromParent();
            }
        f->replaceAllUsesWith(nf);   // calls keep their own (old) type: adaptCalls adapts them
        f->eraseFromParent();
    }
    std::vector<CallInst*> calls;
    for (auto& f : m.functions())
        for (auto& bb : f)
            for (auto& inst : bb)
                if (auto* ci = dyn_cast<CallInst>(&inst))
                    if (!ci->isInlineAsm() && !isa<Function>(ci->getCalledOperand()->stripPointerCasts()) &&
                        ci->getType()->isVoidTy() && !ci->getFunctionType()->isVarArg() &&
                        sretIndex(ci->getAttributes(), ci->arg_size()) >= 0)
                        calls.push_back(ci);
    for (CallInst* ci : calls) {
        FunctionType* nt = FunctionType::get(ptrTy, ci->getFunctionType()->params(), false);
        SmallVector<Value*, 8> args(ci->args());
        SmallVector<OperandBundleDef, 1> bundles;
        ci->getOperandBundlesAsDefs(bundles);
        CallInst* nc = CallInst::Create(nt, ci->getCalledOperand(), args, bundles, "", ci->getIterator());
        nc->setAttributes(ci->getAttributes());
        nc->removeParamAttr(sretIndex(ci->getAttributes(), ci->arg_size()), Attribute::StructRet);
        nc->setCallingConv(ci->getCallingConv());
        nc->setTailCallKind(ci->getTailCallKind());
        nc->setDebugLoc(ci->getDebugLoc());
        ci->eraseFromParent();
    }
    if (log) *log << "sret: " << todo.size() << " functions return their result pointer, " << calls.size()
                  << " indirect calls expect it\n";
    return todo.size();
}

// Preemption points. The Xbox scheduler preempts a thread that spins waiting for another
// one (SX3ResourceLock's spin on the loading screen's lock, retry loops around loads); in the
// port only the thread holding the guest lock runs guest code, so such a spin never ends
// (docs/findings/port_levels_b5.md). Every loop back-edge of the game code reads the word at
// kPreemptFlag (guest memory between the XBE and the module data, zero unless the host's
// watchdog sets it: a thread has waited for the guest lock longer than a quantum) and, when
// it is set, calls the host import pon.Preempt, which hands the guest lock over and takes it
// back (port/host/threads.c). One volatile load and an unlikely branch per iteration.
const uint32_t kPreemptFlag = 0x004AF000;

unsigned insertPreemptPoints(Module& m) {
    LLVMContext& ctx = m.getContext();
    Type* ptrTy = PointerType::getUnqual(ctx);
    FunctionCallee preempt = m.getOrInsertFunction("pon_Preempt", FunctionType::get(Type::getVoidTy(ctx), false));
    auto* pf = cast<Function>(preempt.getCallee());
    pf->addFnAttr("wasm-import-module", "pon");
    pf->addFnAttr("wasm-import-name", "Preempt");
    Constant* flagAddr = addrConst(m, kPreemptFlag, ptrTy);
    MDNode* unlikely = MDBuilder(ctx).createBranchWeights(1, 1u << 20);
    unsigned n = 0;
    for (auto& f : m.functions()) {
        if (f.isDeclaration() || &f == pf) continue;
        DominatorTree dt(f);
        SmallVector<BasicBlock*, 16> latches;
        for (auto& bb : f) {
            if (!dt.isReachableFromEntry(&bb)) continue;
            for (BasicBlock* succ : successors(&bb))
                if (dt.dominates(succ, &bb)) {   // bb -> succ is a back-edge
                    latches.push_back(&bb);
                    break;
                }
        }
        for (BasicBlock* bb : latches) {
            Instruction* term = bb->getTerminator();
            IRBuilder<> b(term);
            Value* flag = b.CreateLoad(b.getInt32Ty(), flagAddr, /*isVolatile=*/true, "pon.preempt.flag");
            Value* set = b.CreateICmpNE(flag, b.getInt32(0));
            Instruction* then = SplitBlockAndInsertIfThen(set, term, false, unlikely);
            IRBuilder<>(then).CreateCall(preempt);
            n++;
        }
    }
    return n;
}

// `from` and the functions it calls through bodies defined here that the bindings leave alone
// (inline bodies), up to a few levels.
std::set<Function*> innerClosure(Function* from, const std::map<std::string, Binding>& binds) {
    std::set<Function*> seen{from};
    std::vector<std::pair<Function*, int>> todo{{from, 0}};
    while (!todo.empty()) {
        auto [f, depth] = todo.back();
        todo.pop_back();
        for (auto& bb : *f)
            for (auto& inst : bb)
                if (auto* cb = dyn_cast<CallBase>(&inst))
                    if (auto* callee = dyn_cast<Function>(cb->getCalledOperand()->stripPointerCasts()))
                        if (depth < 4 && !callee->isDeclaration() && !binds.count(callee->getName().str()) &&
                            seen.insert(callee).second)
                            todo.push_back({callee, depth + 1});
    }
    return seen;
}

struct PonPort : PassInfoMixin<PonPort> {
    PreservedAnalyses run(Module& m, ModuleAnalysisManager&) {
        const char* path = getenv("PON_BIND");
        if (!path) report_fatal_error("pon-port: set PON_BIND");
        auto binds = readBindings(path);
        LLVMContext& ctx = m.getContext();
        Type* ptrTy = PointerType::getUnqual(ctx);

        // Collect first: bindings rename and delete globals.
        std::vector<std::pair<GlobalValue*, Binding>> todo;
        for (auto& f : m.functions())
            if (binds.count(f.getName().str())) todo.push_back({&f, binds[f.getName().str()]});
        for (auto& g : m.globals())
            if (binds.count(g.getName().str())) todo.push_back({&g, binds[g.getName().str()]});
        for (auto& a : m.aliases())
            if (binds.count(a.getName().str())) todo.push_back({&a, binds[a.getName().str()]});

        // llvm.global_ctors: the original initializer table runs instead (port/host).
        if (auto* gc = m.getGlobalVariable("llvm.global_ctors")) gc->eraseFromParent();

        // What every use becomes. valueMap: any use except the callee of a call;
        // calleeMap: the callee of a call (direct calls stay direct).
        DenseMap<GlobalValue*, Constant*> valueMap;
        DenseMap<GlobalValue*, Function*> calleeMap;
        std::set<GlobalValue*> gone;
        for (auto& [gv, b] : todo) {
            if (b.action == "drop") {
                valueMap[gv] = PoisonValue::get(gv->getType());
                gone.insert(gv);
            } else if (b.action == "data") {
                valueMap[gv] = addrConst(m, parseAddr(b.args.at(0)), ptrTy);
                gone.insert(gv);
            } else if (b.action == "func") {
                auto* f = dyn_cast<Function>(gv);
                if (!f) report_fatal_error(Twine("pon-port: func binding on non-function ") + gv->getName());
                uint32_t a = parseAddr(b.args.at(0));
                char name[32];
                snprintf(name, sizeof name, "pon_%08X", a);
                f->addFnAttr("wasm-export-name", name);
                valueMap[f] = addrConst(m, a, ptrTy);
            } else if (b.action == "alias") {
                auto* target = dyn_cast_or_null<Function>(m.getNamedValue(b.args.at(0)));
                if (!target) report_fatal_error(Twine("pon-port: alias target missing: ") + b.args.at(0));
                // A defined (inline) function the target itself calls (through inline bodies): the
                // linker folded a base constructor/destructor with a derived one whose
                // reconstruction calls the base (hkShapePhantomCinfo / hkCachingShapePhantomCinfo,
                // sgTextureProcedure / mgTextureProcedure_SpecularFalloff). Every other caller
                // goes to the target, as in the original; the target keeps the inline body
                // (redirecting those calls too would make it call itself).
                if (auto* gf = dyn_cast<Function>(gv); gf && !gf->isDeclaration()) {
                    std::set<Function*> inner = innerClosure(target, binds);
                    bool calledInside = false;
                    for (Function* f : inner)
                        for (auto& bb : *f)
                            for (auto& inst : bb)
                                if (auto* cb = dyn_cast<CallBase>(&inst))
                                    calledInside |= cb->getCalledOperand()->stripPointerCasts() == gf;
                    if (calledInside) {
                        inner.insert(gf);
                        unsigned moved = 0;
                        for (Use& u : make_early_inc_range(gf->uses()))
                            if (auto* cb = dyn_cast<CallBase>(u.getUser()))
                                if (cb->isCallee(&u) && !inner.count(cb->getFunction())) {
                                    u.set(target);
                                    moved++;
                                }
                        errs() << "pon-port: " << gf->getName() << ": " << moved << " calls to " << target->getName()
                               << " (which calls it itself)\n";
                        continue;
                    }
                }
                calleeMap[gv] = target;
                valueMap[gv] = b.args.size() > 1 ? addrConst(m, parseAddr(b.args[1]), ptrTy) : (Constant*)target;
                gone.insert(gv);
            } else if (b.action == "import") {
                auto* f = dyn_cast<Function>(gv);
                if (!f || !f->isDeclaration()) continue;
                f->addFnAttr("wasm-import-module", b.args.at(0));
                f->addFnAttr("wasm-import-name", b.args.at(1));
            } else if (b.action == "rename") {
                auto* f = dyn_cast<Function>(gv);
                if (!f || !f->isDeclaration()) continue;
                Function* other = m.getFunction(b.args.at(0));
                if (other && other != f) {
                    calleeMap[f] = other;
                    valueMap[f] = other;
                    gone.insert(f);
                } else {
                    f->setName(b.args.at(0));
                }
            }
        }
        removeFromUsed(m, gone);
        for (GlobalValue* gv : gone)
            if (auto* g = dyn_cast<GlobalVariable>(gv); g && g->hasInitializer()) g->setInitializer(nullptr);

        // One bulk rewrite (memoised over constants): linear in the module's size.
        DenseMap<Constant*, Constant*> cache;
        std::function<Constant*(Constant*)> mapConst = [&](Constant* c) -> Constant* {
            if (auto* gv = dyn_cast<GlobalValue>(c)) {
                auto it = valueMap.find(gv);
                return it == valueMap.end() ? c : it->second;
            }
            if (c->getNumOperands() == 0 || isa<BlockAddress>(c) || isa<DSOLocalEquivalent>(c) || isa<NoCFIValue>(c))
                return c;
            auto hit = cache.find(c);
            if (hit != cache.end()) return hit->second;
            SmallVector<Constant*, 16> ops;
            bool changed = false;
            for (auto& op : c->operands()) {
                auto* o = cast<Constant>(op.get());
                Constant* n = mapConst(o);
                changed |= n != o;
                ops.push_back(n);
            }
            Constant* r = c;
            if (changed) {
                if (auto* ca = dyn_cast<ConstantArray>(c)) r = ConstantArray::get(ca->getType(), ops);
                else if (auto* cs = dyn_cast<ConstantStruct>(c)) r = ConstantStruct::get(cs->getType(), ops);
                else if (isa<ConstantVector>(c)) r = ConstantVector::get(ops);
                else if (auto* ce = dyn_cast<ConstantExpr>(c)) r = ce->getWithOperands(ops);
                else report_fatal_error("pon-port: cannot remap constant");
            }
            cache[c] = r;
            return r;
        };
        for (auto& g : m.globals())
            if (g.hasInitializer() && !gone.count(&g) && !g.getName().starts_with("llvm."))
                g.setInitializer(mapConst(g.getInitializer()));
        for (auto& a : m.aliases())   // an alias keeps its function (only aliases of data move)
            if (!gone.count(&a) && !isa<Function>(a.getAliasee()->stripPointerCasts()))
                a.setAliasee(mapConst(a.getAliasee()));
        for (auto& f : m.functions())
            for (auto& bb : f)
                for (auto& inst : bb) {
                    auto* cb = dyn_cast<CallBase>(&inst);
                    for (Use& u : inst.operands()) {
                        auto* c = dyn_cast<Constant>(u.get());
                        if (!c) continue;
                        if (cb && cb->isCallee(&u)) {
                            if (auto* gv = dyn_cast<GlobalValue>(c)) {
                                auto it = calleeMap.find(gv);
                                if (it != calleeMap.end()) u.set(it->second);
                                continue;                      // direct call: keep
                            }
                        }
                        Constant* n = mapConst(c);
                        if (n != c) u.set(n);
                    }
                }
        // An alias of a function that the bindings redirect (`alias` NAME: clang's `??_E` next
        // to a `??_G` the i386 link binds to another function's address) follows it.
        for (auto& a : m.aliases()) {
            if (gone.count(&a)) continue;
            if (auto* f = dyn_cast<Function>(a.getAliasee()->stripPointerCasts()))
                if (gone.count(f)) {
                    auto it = calleeMap.find(f);
                    if (it != calleeMap.end()) a.setAliasee(it->second);
                }
        }
        for (GlobalValue* gv : gone) {
            if (!gv->use_empty()) {
                // Only dead constants can still refer to it.
                gv->removeDeadConstantUsers();
                if (!gv->use_empty()) {
                    errs() << "pon-port: " << gv->getName() << " still used after rewrite; replaced\n";
                    gv->replaceAllUsesWith(valueMap.count(gv) ? valueMap[gv] : PoisonValue::get(gv->getType()));
                }
            }
            gv->eraseFromParent();
        }

        // x86 intrinsics -> port/libc functions.
        std::vector<Function*> intrinsics;
        for (auto& f : m.functions())
            if (f.getName().starts_with("llvm.x86.")) intrinsics.push_back(&f);
        for (Function* f : intrinsics) {
            std::string name = "pon_" + f->getName().substr(5).str();
            for (char& c : name)
                if (c == '.') c = '_';
            FunctionCallee repl = m.getOrInsertFunction(name, f->getFunctionType());
            f->replaceAllUsesWith(repl.getCallee());
            f->eraseFromParent();
        }

        // x86 conventions of direct calls that differ from the callee's in where the
        // first argument goes (thiscall: ECX; the others: the stack).
        DenseMap<CallInst*, int> ccShift;
        for (auto& f : m.functions())
            for (auto& bb : f)
                for (auto& inst : bb)
                    if (auto* ci = dyn_cast<CallInst>(&inst))
                        if (auto* callee = dyn_cast<Function>(ci->getCalledOperand()->stripPointerCasts()))
                            if (!callee->isIntrinsic() && !ci->isInlineAsm()) {
                                bool callThis = ci->getCallingConv() == CallingConv::X86_ThisCall;
                                bool defThis = callee->getCallingConv() == CallingConv::X86_ThisCall;
                                bool fast = ci->getCallingConv() == CallingConv::X86_FastCall ||
                                            callee->getCallingConv() == CallingConv::X86_FastCall;
                                if (callThis != defThis && !fast) ccShift[ci] = callThis ? -1 : +1;
                            }

        // Calls: inline asm, calling conventions, inalloca, musttail.
        for (auto& f : m.functions()) {
            for (auto& bb : f) {
                for (auto it = bb.begin(); it != bb.end();) {
                    Instruction* inst = &*it++;
                    if (auto* ci = dyn_cast<CallInst>(inst)) {
                        if (ci->isInlineAsm()) {
                            rewriteInlineAsm(ci);
                            continue;
                        }
                        if (ci->isMustTailCall()) ci->setTailCallKind(CallInst::TCK_Tail);
                    }
                    if (auto* cb = dyn_cast<CallBase>(inst)) {
                        cb->setCallingConv(CallingConv::C);
                        for (unsigned i = 0; i < cb->arg_size(); i++) {
                            cb->removeParamAttr(i, Attribute::InReg);
                            cb->removeParamAttr(i, Attribute::InAlloca);
                        }
                        cb->removeRetAttr(Attribute::InReg);
                    }
                    if (auto* ai = dyn_cast<AllocaInst>(inst)) ai->setUsedWithInAlloca(false);
                }
            }
        }

        // Functions and globals: COFF-only properties.
        for (auto& f : m.functions()) {
            f.setCallingConv(CallingConv::C);
            for (unsigned i = 0; i < f.arg_size(); i++) {
                f.removeParamAttr(i, Attribute::InReg);
                f.removeParamAttr(i, Attribute::InAlloca);
            }
            f.removeRetAttr(Attribute::InReg);
            for (const char* a : {"target-cpu", "target-features", "tune-cpu", "stack-probe-size", "probe-stack",
                                  "min-legal-vector-width"})
                f.removeFnAttr(a);
            f.setDLLStorageClass(GlobalValue::DefaultStorageClass);
            f.setSection("");
        }
        for (auto& g : m.globals()) {
            g.setDLLStorageClass(GlobalValue::DefaultStorageClass);
            if (g.getSection() != "llvm.metadata") g.setSection("");
        }
        for (auto& a : m.aliases()) a.setDLLStorageClass(GlobalValue::DefaultStorageClass);
        for (auto& [name, c] : m.getComdatSymbolTable()) c.setSelectionKind(Comdat::Any);

        // After the bindings (aliases now call their definitions directly).
        {
            std::error_code ec;
            std::unique_ptr<raw_fd_ostream> log;
            if (const char* lp = getenv("PON_ADAPT_LOG")) log = std::make_unique<raw_fd_ostream>(lp, ec);
            sretReturns(m, &errs());
            adaptCalls(m, log.get(), ccShift);
        }
        if (!getenv("PON_NO_PREEMPT_POINTS")) {
            unsigned n = insertPreemptPoints(m);
            errs() << "pon-port: " << n << " preemption points (loop back-edges)\n";
        }

        m.setTargetTriple(Triple(kWasmTriple));
        m.setDataLayout(kWasmLayout);
        return PreservedAnalyses::none();
    }
};

}  // namespace

extern "C" LLVM_ATTRIBUTE_WEAK PassPluginLibraryInfo llvmGetPassPluginInfo() {
    return {LLVM_PLUGIN_API_VERSION, "PonPort", "0.1", [](PassBuilder& pb) {
                pb.registerPipelineParsingCallback(
                    [](StringRef name, ModulePassManager& mpm, ArrayRef<PassBuilder::PipelineElement>) {
                        if (name == "pon-dump") {
                            mpm.addPass(PonDump());
                            return true;
                        }
                        if (name == "pon-port") {
                            mpm.addPass(PonPort());
                            return true;
                        }
                        return false;
                    });
            }};
}
