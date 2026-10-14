// SG_FastInstanceDraw.h - sgFastInstanceDraw (Z:\M3\Code\SG\SG_FastInstanceDraw.cpp,
// the __FILE__ of the allocations in 0x0015FBEC and 0x0016019E), 0x0015F4B9-0x00160212.
//
// Class names original (RTTI): SX3FastInstanceDraw (abstract base, vftable
// 0x002AD3BC, slots 1-9 _purecall) and sgFastInstanceDraw (vftable 0x002AD3E8),
// its only derived class, created by Matrix\Shared\Rendering\SX3FastInstanceDraw.cpp
// (0x000A884D) for the critter flocks (SX3Critters.cpp drives it through the
// vftable). Method and member names are descriptive (hypotheses).
//
// How it works (observed): Begin creates an actor of the flock's kind and
// allocates one block for vertex and index data; AddFrame then bakes one
// animation frame of the actor's first mesh into a new mesh (positions and
// normals transformed by the skinned bone matrices, texture coordinates and
// indices copied); Draw files a frame's mesh into the current display's render
// lists 5 (and 6 when 0x0015D6C4 says so) with the instance's matrix.
#pragma once
#include <pon/pon.h>

#include "unknown/VectorMath.h"

struct FidActor;
class FidMesh;

// SX3Critters.cpp's SX3CritterAnimSet (0x148 bytes, constructor 0x000BBE27): the
// base class keeps one (the flock that registered compares it).
struct FidAnimSet {
    u8 m_data[0x148];
    FidAnimSet();                                   // 0x000BBE27 (config/symbols.d/SG_FastInstanceDraw.tsv)
};
PON_SIZE(FidAnimSet, 0x148);

class SX3FastInstanceDraw {
public:
    SX3FastInstanceDraw();                          // 0x0015F4B9 (out of line; called by the derived constructor)
    // Inline: the deleting destructor 0x0015F4D5 contains it; an out-of-line
    // copy (0x0015F4CE) serves the derived destructor's unwind table. The empty
    // statement keeps the vftable store.
    virtual ~SX3FastInstanceDraw() { ; }
    // Slots 1-9 are pure (_purecall) in the original. Declared non-pure: clang
    // makes the deleting destructor of an abstract class a trap, MSVC emits a
    // real one (0x0015F4D5).
    virtual void vf01();
    virtual int AddFrame(int index);
    virtual void Begin(int count, int actorType);
    virtual void End();
    virtual void Update();
    virtual void SetAnim(int anim);
    virtual void Draw(u32 frame, const Mat4* world);
    virtual void vf08(int a, int b);
    virtual void vf09(int a, int b, int c);

    u32 m_04;                  // 0x04: not set here
    s32 m_actorType;           // 0x08: Begin's actor type
    FidAnimSet m_anims;        // 0x0C
};
PON_SIZE(SX3FastInstanceDraw, 0x154);

class sgFastInstanceDraw : public SX3FastInstanceDraw {
public:
    sgFastInstanceDraw();                           // 0x0015F4F2
    virtual ~sgFastInstanceDraw();                  // 0x0015FA91 (deleting destructor 0x0015FAE9)
    virtual void vf01();                            // 1: 0x000187A3 (empty, folded)
    virtual int AddFrame(int index);                // 2: 0x0015FBEC (returns 0)
    virtual void Begin(int count, int actorType);   // 3: 0x0016019E
    virtual void End();                             // 4: 0x0015F5B9: frees the actor
    virtual void Update();                          // 5: 0x0015F5CD: updates the actor's skeleton
    virtual void SetAnim(int anim);                 // 6: 0x0015F64A
    virtual void Draw(u32 frame, const Mat4* world);   // 7: 0x0015F8B8
    virtual void vf08(int a, int b);                // 8: 0x0016F111 (empty `ret 8`, folded with sgMaterial's)
    virtual void vf09(int a, int b, int c);         // 9: 0x0016F108 (empty `ret 0xC`, folded)

    void ReleaseFrames();                           // 0x0015F530
    void AllocVertexData();                         // 0x0015FB05

    FidActor* m_actor;         // 0x154: created by Begin, freed by End (not initialised)
    u32 m_158;                 // 0x158
    FidMesh** m_frames;        // 0x15C: `count` meshes (Begin)
    s32 m_frameCount;          // 0x160: frames added
    s32 m_capacity;            // 0x164: Begin's count
    void* m_memory;            // 0x168: "sgFastInstanceDraw VertexData" (platform memalign)
    u8* m_vertexData;          // 0x16C: from the resource manager's 0x0016AA02
    u32 m_memorySize;          // 0x170
    u8* m_indexData;           // 0x174: after (capacity + 2) frames of vertices
};
PON_OFFSET(sgFastInstanceDraw, m_actor, 0x154);
PON_OFFSET(sgFastInstanceDraw, m_frames, 0x15C);
PON_OFFSET(sgFastInstanceDraw, m_indexData, 0x174);
PON_SIZE(sgFastInstanceDraw, 0x178);

// Out-of-line copy of the base destructor (0x0015F4CE).
void __thiscall SX3FastInstanceDraw_Destruct(SX3FastInstanceDraw* self);

// /GL statics with register arguments (config/custom_conventions.d), taken as
// leading cdecl arguments.
// ESI = source position, EBX = output position, EDI = output normal.
void sgFastInstanceDraw_SkinVertex(const Vec3* pos, Vec3* outPos, Vec3* outNormal, const Vec3* normal,
                                   const Vec4* bones01, const Vec4* bones23);   // 0x0015F674
// EAX = first slot, EDX = count.
void sgFastInstanceDraw_CopyMatrices(s32 first, s32 count, const Mat4* src);   // 0x0015F953
// ECX = model part.
u8 sgFastInstanceDraw_LoadBoneMatrices(s32 part, FidActor* actor);             // 0x0015F990
