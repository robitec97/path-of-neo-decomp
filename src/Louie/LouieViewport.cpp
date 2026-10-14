// LouieViewport.cpp - Z:\M3\Code\Louie\LouieViewport.cpp (0x001480CB-0x00148635).
// See LouieViewport.h. Bounds: the text source code ends with "louie_text_file";
// DialogMan.cpp starts with CDialogTracker's constructor (0x00148636).
#include "Louie/LouieViewport.h"

#include <pon/crt.h>

#include "unknown/RimTrace.h"

#define LOUIEVIEWPORT_FILE "Z:\\M3\\Code\\Louie\\LouieViewport.cpp"
#define KEEP_NULL_CHECK() __asm__ volatile("" ::: "memory")

// ---- externals ----------------------------------------------------------------------------------
PON_REF(0x0013FC50, &LouieBounds::GetWidth);
PON_REF(0x0013FC57, &LouieBounds::GetHeight);
PON_REF(0x0013847B, &LouieViewport::SetDefaults);
PON_REF(0x0013EF94, &LouieRenderObject::GetPosition);
PON_REF(0x0013EFB6, &LouieRenderObject::GetSize);
// Allocates a copy of a render object of its type into *slot (LouieFile.cpp area).
void Louie_CloneRenderObject_00140161(LouieRenderObject** slot, LouieRenderObject* object);
PON_REF(0x00140161, &Louie_CloneRenderObject_00140161);
// The out-of-line ~LouieRenderObject (LouieRenderObject.cpp).
void __thiscall LouieRenderObject_Destruct(LouieRenderObject* self);
// LouieFile::AddMovie (LouieFile.cpp): the file keeps the object's movie running.
struct LouieViewportFile {
    void AddMovie_00138615(LouieRenderObject* object);
};
PON_REF(0x00138615, &LouieViewportFile::AddMovie_00138615);
// The tree iterator's "remove the current node and step" (LouieFile.cpp area).
struct LouieTreeRemoveIter {
    SUTreeNode* m_node;
    void* m_tree;
    void Begin();                      // 0x0013C5D0
    void Remove();                     // 0x001406E7
};
PON_REF(0x0013C5D0, &LouieTreeRemoveIter::Begin);
PON_REF(0x001406E7, &LouieTreeRemoveIter::Remove);
// Instances elsewhere: AllocNodes (0x0013FFC9, LouieFile.cpp area) and the folded Insert.
template <> void LouieRenderTree::AllocNodes(Node** out, s32 count);
template <> void LouieRenderTree::Insert(Node* node, s32 key);
PON_REF(0x0013FFC9, &LouieRenderTree::AllocNodes);
PON_REF(0x0014769E, &LouieRenderTree::Insert);

// ---- test fixtures ------------------------------------------------------------------------------
// `this` = 0x4F000100. "cache": three slots at 0x4E000000 (two objects with the
// LouieRenderObjectBlit vftable), size {1|3}, used {0|1|2}.
// PON_FIXTURE cache: poke=0x4F000128:{0x4E000000|0x4E000000|0} poke=0x4F00012C:{1|3|3} poke=0x4F000130:{0|1|2}
// PON_FIXTURE cache: poke=0x4E000000:{0x4E100000|0} poke=0x4E000004:{0|0x4E200000} poke=0x4E000008:0x4E300000
// PON_FIXTURE cache: poke=0x4E100000:0x002A98C8 poke=0x4E200000:0x002A98C8 poke=0x4E300000:0x002A98C8
// PON_FIXTURE cache: poke=0x4F0001AC:{2|8}

// PON_TEST: conv=thiscall ret=void use=cache
PON_FUNC(0x001480CB) void LouieViewport::FreeCachePrims() {
    if (m_cache != NULL) {
        for (s32 i = 0; i < m_cacheSize; i++) {
            if (m_cache[i] != NULL)
                m_cache[i]->FreePrims();
        }
    }
}

// PON_TEST: conv=thiscall ret=void use=cache stub=0x00046D5B:{0x4E400000}
PON_FUNC(0x001480F4) void LouieViewport::ReallocCache() {
    LouieRenderObject** old = m_cache;
    s32 oldSize = m_cacheSize;
    m_cacheSize = m_cacheGrowBy + oldSize;
    m_cache = (LouieRenderObject**)operator new(m_cacheSize * 4, LOUIEVIEWPORT_FILE, 0xD0);
    memset(m_cache, 0, m_cacheSize << 2);
    memcpy(m_cache, old, oldSize << 2);
    operator delete(old);
    RimTrace("LouieViewport::ReallocCache.  Resize from %d to %d entries\n", oldSize, m_cacheSize);
}

// The next cache slot gets a copy of the object (allocated on first use).
// PON_TEST: conv=thiscall args=ptr ret=ptr use=cache
PON_FUNC(0x00148159) LouieRenderObject* LouieViewport::GetCacheObject(LouieRenderObject* object) {
    LouieRenderObject** slot = &m_cache[m_cacheUsed];
    if (*slot == NULL)
        Louie_CloneRenderObject_00140161(slot, object);
    else
        (*slot)->CopyFrom(object);
    s32 used = m_cacheUsed;
    if (used >= m_cacheSize - 1)
        ReallocCache();
    m_cacheUsed++;
    return m_cache[used];
}

// Texts always; other objects with their position inside -1..2 (NaN is outside).
// PON_TEST: conv=thiscall args={0|0x40000100} ret=int poke=0x40000114:{2|3}
// PON_TEST: poke=0x40000120:{0|0xBF800000|0xBF800001|0x40000000|0x40000001|0x7FC00000|0x3F000000}
// PON_TEST: poke=0x40000124:{0|0xBF800000|0xBF800001|0x40000000|0x40000001|0x7FC00000|0x3F000000|0x3F800000|0}
PON_FUNC(0x001481A2) BOOL LouieViewport::IsVisible(LouieRenderObject* object) {
    if (object == NULL)
        return FALSE;
    if (object->m_type != 3) {
        f32 x = object->m_position[0];
        f32 y = object->m_position[1];
        if (!(x >= -1.0f) || !(y >= -1.0f) || !(2.0f >= x) || !(2.0f >= y))
            return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=void
PON_FUNC(0x001481E8) void LouieViewport::RenderText(LouieRenderObjectText* text, LouieFile* file) {
    text->Render(file, this);
}

// Places a copied object in a layer group: scaled from the group's bounds to
// its size, offset by its position; alpha multiplied by the group's.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void seeds=256 execute=0x0013FC50,0x0013FC57
// PON_TEST: out=0x0013EF94:0:{0x3F000000|0x3DCCCCCD|0x41200000} out=0x0013EF94:1:{0x3E800000|0x3F333333|0}
// PON_TEST: out=0x0013EF94:2:{0x3F800000|0x40000000} out=0x0013EFB6:0:{0x3F800000|0x3EAAAAAB|0x40400000}
// PON_TEST: out=0x0013EFB6:1:{0x3F800000|0x3DCCCCCD|0x3F19999A} out=0x0013EFB6:2:{0|0x3F800000}
// PON_TEST: out=0x00145F36:0:{0x3F000000|0x3F800000} out=0x00145F36:3:{0x3F000000|0x3E99999A|0x3F7FFFFF}
// PON_TEST: poke=0x40200100:{0|0x3DCCCCCD} poke=0x40200104:{0x3F800000|0x3F4CCCCD} poke=0x40200108:{0|0x3E4CCCCD}
// PON_TEST: poke=0x4020010C:{0x3F800000|0x3F666666|0x40400000}
PON_FUNC(0x001481F9) void LouieViewport::TransformObject(LouieRenderObject* object, LouieRenderObject* group,
                                                        LouieBounds* bounds) {
    f32 ox, oy, oz;
    object->GetPosition(&ox, &oy, &oz);
    f32 gx, gy, gz;
    group->GetPosition(&gx, &gy, &gz);
    f32 w, h, d;
    group->GetSize(&w, &h, &d);
    f32 sx = (f32)((x87)w / bounds->GetWidth());
    f32 sy = (f32)((x87)h / bounds->GetHeight());
    object->GetSize(&w, &h, &d);
    object->m_size[2] = d;
    object->m_size[0] = sx * w;
    object->m_size[1] = sy * h;
    object->m_position[1] = (oy - bounds->m_y0) * sy + gy;
    object->m_position[2] = gz;
    object->m_position[0] = (f32)(((x87)ox - (x87)bounds->m_x0) * (x87)sx + (x87)gx);
    f32 r, g, b, groupAlpha, alpha;
    group->GetColour(&r, &g, &b, &groupAlpha);
    object->GetColour(&r, &g, &b, &alpha);
    groupAlpha = alpha * groupAlpha;
    object->SetBaseColour(r, g, b, groupAlpha);
}

// The tree destructor's out-of-line copy (a jmp to Clear).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0014831C) void __thiscall LouieRenderTree_Destruct(LouieRenderTree* self) {
    self->~LouieRenderTree();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x4E000000} poke=0x4F000114:{0|0x4E100000}
// PON_TEST: poke=0x4E100000:0 poke=0x4E100014:0
template <> PON_FUNC(0x00148321) void LouieRenderTree::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall args={0|2} ret=void
template <> PON_FUNC(0x00148366) void LouieRenderTree::AddBlock(s32 count) {
    LouieTreeAddBlockBody(this, count);
}

// PON_TEST: conv=thiscall args=ptr,int ret=ptr
template <> PON_FUNC(0x00148387) LouieRenderTree::LouieTree(const char* name, s32 growBy) {
    m_pool = NULL;
    m_next = NULL;
    m_growBy = growBy;
    Clear();
}

// Removes every node (the iterator's remove steps to the next one). The tree
// at `this`: a root 0x4E000000 with an optional left child 0x4E100000.
// PON_TEST: conv=thiscall ret=void execute=0x0013C5D0,0x001406E7 poke=0x4F000108:{0x4E000000|0}
// PON_TEST: poke=0x4F00010C:{1|2} poke=0x4F000110:0 poke=0x4E000000:{0|0x4E100000} poke=0x4E000004:0
// PON_TEST: poke=0x4E000008:0 poke=0x4E00000C:1 poke=0x4E100000:0 poke=0x4E100004:0 poke=0x4E100008:0x4E000000
// PON_TEST: poke=0x4E10000C:0
template <> PON_FUNC(0x001483A3) void LouieRenderTree::ReleaseAll() {
    LouieTreeRemoveIter it;
    it.m_node = NULL;
    it.m_tree = this;
    it.Begin();
    while (it.m_node != NULL)
        it.Remove();
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000114:{0|0x4E100000}
// PON_TEST: stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x001483C9) void LouieRenderTree::Grow(s32 count) {
    LouieTreeGrowBody(this, count);
}

// PON_TEST: conv=thiscall args={4|16},{2|8} ret=ptr stub=0x00046D5B:{0x4E000000}
PON_FUNC(0x0014845D) LouieViewport::LouieViewport(s32 cacheSize, s32 growBy) : m_tree("LouieRenderObjects", growBy) {
    m_cacheGrowBy = growBy;
    m_cache = (LouieRenderObject**)operator new(cacheSize << 2, LOUIEVIEWPORT_FILE, 0x14);
    m_cacheSize = cacheSize;
    memset(m_cache, 0, cacheSize << 2);
    SetDefaults();
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001484CC) void LouieViewport::ReleaseAll() {
    m_tree.ReleaseAll();
    m_cacheUsed = 0;
}

// Overflow chain as in LouieTextSource.cpp's GetFreeNode tests.
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000110:{0|0x4E000000} poke=0x4F000114:{0|0x4E100000} poke=0x4F000118:{0|1}
// PON_TEST: poke=0x4E100010:{0|0x4E000040} poke=0x4E100014:{0|0x4E200000} poke=0x4E100018:{0|1} poke=0x4E10001C:0x4E100010
// PON_TEST: poke=0x4E200010:{0|0x4E000080} poke=0x4E200014:0 poke=0x4E200018:{0|1} poke=0x4E20001C:0x4E200010
// PON_TEST: poke=0x4F00011C:0x4F000110 out=0x001483C9:0:{0x4E0000C0}
template <> PON_FUNC(0x001484DD) LouieRenderTree::Node* LouieRenderTree::GetFreeNode() {
    return LouieTreeGetFreeNodeBody(this);
}

// PON_TEST: conv=thiscall ret=void use=cache
PON_FUNC(0x00148523) LouieViewport::~LouieViewport() {
    for (s32 i = 0; i < m_cacheSize; i++) {
        LouieRenderObject* object = m_cache[i];
        if (object != NULL) {
            LouieRenderObject_Destruct(object);
            operator delete(object);
        }
    }
    operator delete(m_cache);
    ReleaseAll();
}

// Adds a visible, not fully transparent object: texts lay out their glyphs
// (which come back here), other objects are copied into the cache, placed in
// the group (if any) and inserted by depth; the file is told about the copy.
// PON_TEST: conv=thiscall args=ptr,{0|0x40100100},{0|0x40200100},ptr ret=ptr stub=0x00145E5E:{0|0x100|1}
// PON_TEST: stub=0x001481A2:{1|1|0} poke=0x40000114:{2|3|2} stub=0x001484DD:{0x4E000000} stub=0x00148159:{0x4E100000}
// PON_TEST: out=0x0013EF94:2:{0x3F800000|0x40E00000|0xC0400000|0x4F000000}
PON_FUNC(0x00148589) LouieRenderObject* LouieViewport::AddObject(LouieRenderObject* object, LouieFile* file,
                                                                 LouieRenderObject* group, LouieBounds* bounds) {
    if (!(u8)object->IsTransparent() && IsVisible(object)) {
        if (object->m_type == 3) {
            RenderText((LouieRenderObjectText*)object, file);
            return NULL;
        }
        f32 x, y, z;
        object->GetPosition(&x, &y, &z);
        LouieRenderTree::Node* node = m_tree.GetFreeNode();
        m_tree.m_count++;
        LouieRenderObject* copy = GetCacheObject(object);
        copy->TakeColour(object);
        if (group != NULL)
            TransformObject(copy, group, bounds);
        node->m_data = copy;
        m_tree.Insert(node, (s32)z);
        if (file != NULL)
            ((LouieViewportFile*)file)->AddMovie_00138615(copy);
        return copy;
    }
    return NULL;
}
