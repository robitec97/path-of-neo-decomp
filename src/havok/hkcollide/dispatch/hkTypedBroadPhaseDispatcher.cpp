// hkTypedBroadPhaseDispatcher.cpp - Havok library: the world's broad phase
// pair dispatcher and the sort of broad phase pairs (0x00206960-0x00206C7F).
//
// Library code reconstructed from the binary (no RTTI, no strings). The world
// (0x001AA8A0) allocates 0x104 bytes (memory class 0x22): an 8 x 8 table of
// broad phase listeners indexed by the two handles' types, every entry first
// pointing at the embedded null listener (+0x100, vftable 0x002B9FE4: the
// deleting destructor 0x00206970 and two empty slots). The world then puts its
// own listeners into some entries. hkdynamics.h (src/havok/hkdynamics/)
// declares the part of the class the world uses; it has no constructor or
// destructor, so those two are thiscall functions here. Names are hypotheses
// (Havok's own class name for the world's pair dispatcher).
#include "havok/hkdynamics/hkdynamics.h"

// A broad phase handle (the collidable's +0x10): an id that orders pairs and
// the owner's type, which selects the listener.
struct hkTypedBroadPhaseHandleView {
    u32 m_00;
    u32 m_id;     // 0x04
    s32 m_type;   // 0x08: 1 = entity, 2 = phantom (hkCollidable::m_type)
};
static inline const hkTypedBroadPhaseHandleView* hkHandleView(const void* handle) {
    return (const hkTypedBroadPhaseHandleView*)handle;
}
// The collidable owning a handle (NULL for none). The barriers keep clang from
// dropping the NULL test (the handle was read before; the result is passed by
// reference); MSVC keeps it.
static inline const hkCollidable* hkCollidableOfHandle(const void* handle) {
    __asm__("" : "+r"(handle));
    const hkCollidable* c = handle != NULL ? (const hkCollidable*)((const u8*)handle - 0x10) : NULL;
    __asm__("" : "+r"(c));
    return c;
}

// The listener every table entry starts with: does nothing.
class hkNullBroadPhaseListener : public hkBroadPhaseListener {
public:
    ~hkNullBroadPhaseListener();   // the folded out-of-line 0x001A6C10 (config/symbols.d)
    void addCollisionPair(const hkBroadPhaseHandlePair& pair) override;      // 0x001B60D0 (folded `ret 4`)
    void removeCollisionPair(const hkBroadPhaseHandlePair& pair) override;   // 0x001B60D0
};

// The dispatcher's whole layout.
struct hkTypedBroadPhaseDispatcherLayout {
    hkBroadPhaseListener* m_listeners[8][8];   // 0x000: [type of a][type of b]
    u8 m_nullListener[4];                      // 0x100: hkNullBroadPhaseListener
};
PON_SIZE(hkTypedBroadPhaseDispatcherLayout, 0x104);
static inline hkTypedBroadPhaseDispatcherLayout* hkLayout(hkTypedBroadPhaseDispatcher* d) {
    return (hkTypedBroadPhaseDispatcherLayout*)d;
}

hkTypedBroadPhaseDispatcher* __thiscall hkTypedBroadPhaseDispatcher_construct_00206B20(hkTypedBroadPhaseDispatcher* self);
void __thiscall hkTypedBroadPhaseDispatcher_destruct_00206960(hkTypedBroadPhaseDispatcher* self);

// The pair comparison of the sort: by the first handle's id, then the second's.
struct hkBroadPhaseHandlePairLess {
    u8 m_unused;   // MSVC passes the empty comparison object as one zeroed byte
    bool operator()(const hkBroadPhaseHandlePair& x, const hkBroadPhaseHandlePair& y) const {
        u32 xa = hkHandleView(x.m_a)->m_id;
        u32 ya = hkHandleView(y.m_a)->m_id;
        return xa < ya || (xa == ya && hkHandleView(x.m_b)->m_id < hkHandleView(y.m_b)->m_id);
    }
};
void hkBroadPhaseHandlePair_quickSort_00206B60(hkBroadPhaseHandlePair* pairs, int lo, int hi,
                                               hkBroadPhaseHandlePairLess less);
void hkBroadPhaseHandlePair_sort_00206C30(hkBroadPhaseHandlePair* pairs, int n);

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "handles": four collidables' broad phase handles (collidable + 0x10):
// H1 = 0x4D000010 (id 1, type 1), H2 = 0x4D000050 (id 2, type 2),
// H3 = 0x4D000090 (id 3, type 1), H4 = 0x4D0000D0 (id 3 or 5, type 2).
// PON_FIXTURE handles: poke=0x4D000014:1 poke=0x4D000018:1 poke=0x4D000054:2 poke=0x4D000058:2
// PON_FIXTURE handles: poke=0x4D000094:3 poke=0x4D000098:1 poke=0x4D0000D4:{5|3} poke=0x4D0000D8:2

// The world's dispatcher destructor: the embedded null listener's (inline)
// destructor, which leaves the listener base's vftable.
// PON_TEST: conv=thiscall ret=void poke=0x4F000200:0x002B9FE4
PON_FUNC(0x00206960) void __thiscall hkTypedBroadPhaseDispatcher_destruct_00206960(hkTypedBroadPhaseDispatcher* self) {
    ((hkBroadPhaseListener*)hkLayout(self)->m_nullListener)->hkBroadPhaseListener::~hkBroadPhaseListener();
}

// Reports the pairs that appear (new, if the filter allows them) and
// disappear (removed): both lists are sorted by id; a pair in both lists is
// unchanged. Listeners come from the table by the two handles' types; the
// filter answers through the hkBool it returns.
// "lists": new pairs at 0x40000100 (H1-H2, H1-H4, H3-H4), removed pairs at
// 0x40100100 (H1-H2 or H1-H3, then H2-H3 or H3-H4); listener table entries
// [1][1], [1][2], [2][1], [2][2] -> listener 0x4C000000 (fake slots 1 / 2);
// the filter 0x4C100000 (fake slot 0) answers yes / no through 0x4C200000 /
// 0x4C200010.
// Some seeds have a NULL handle in a new pair (the collidable is then NULL);
// page 0 is poked so that such a handle reads as id 0 or 9, type 1.
// PON_TEST: conv=thiscall args=0x40000100,{0|1|3|3},0x40100100,{0|1|2|2},0x4C100000 ret=void use=handles
// PON_TEST: poke=0x40000100:0x4D000010 poke=0x40000104:0x4D000050 poke=0x40000108:{0x4D000010|0|0x4D000010}
// PON_TEST: poke=0x4000010C:{0x4D0000D0|0|0x4D0000D0} poke=0x40000110:{0x4D000090|0x4D000090|0}
// PON_TEST: poke=0x40000114:{0x4D0000D0|0|0x4D0000D0|0x4D0000D0} poke=0x00000004:{0|9} poke=0x00000008:1
// PON_TEST: poke=0x40100100:0x4D000010 poke=0x40100104:{0x4D000050|0x4D000090|0x4D0000D0}
// PON_TEST: poke=0x40100108:{0x4D000050|0x4D000090} poke=0x4010010C:{0x4D000090|0x4D0000D0}
// PON_TEST: poke=0x4F000124:0x4C000000 poke=0x4F000128:0x4C000000 poke=0x4F000144:0x4C000000
// PON_TEST: poke=0x4F000148:0x4C000000 poke=0x4C000000:0x4A400000 poke=0x4A400004:0x5C400004
// PON_TEST: poke=0x4A400008:0x5C400008 poke=0x4C100000:0x4A410000 poke=0x4A410000:0x5C410000
// PON_TEST: poke=0x4C200000:1 poke=0x4C200010:0 stub=0x5C410000:{0x4C200000|0x4C200010|0x4C200000}
PON_FUNC(0x002069A0) void hkTypedBroadPhaseDispatcher::addPairs(hkBroadPhaseHandlePair* newPairs, int numNew,
                                                                 hkBroadPhaseHandlePair* delPairs, int numDel,
                                                                 const hkCollidableCollidableFilter* filter) {
    hkTypedBroadPhaseDispatcherLayout* d = hkLayout(this);
    hkBroadPhaseHandlePair* newEnd = newPairs + numNew;
    hkBroadPhaseHandlePair* delEnd = delPairs + numDel;
    while (newPairs != newEnd && delPairs != delEnd) {
        u32 delA = hkHandleView(delPairs->m_a)->m_id;
        u32 newA = hkHandleView(newPairs->m_a)->m_id;
        if (delA == newA && hkHandleView(delPairs->m_b)->m_id == hkHandleView(newPairs->m_b)->m_id) {
            newPairs++;
            delPairs++;
        } else if (delA < newA || (delA == newA && hkHandleView(delPairs->m_b)->m_id < hkHandleView(newPairs->m_b)->m_id)) {
            d->m_listeners[hkHandleView(delPairs->m_a)->m_type][hkHandleView(delPairs->m_b)->m_type]
                ->removeCollisionPair(*delPairs);
            delPairs++;
        } else {
            hkBool result;
            const hkCollidable* a = hkCollidableOfHandle(newPairs->m_a);
            const hkCollidable* b = hkCollidableOfHandle(newPairs->m_b);
            if (filter->isCollisionEnabled(&result, *a, *b)->m_bool)
                d->m_listeners[hkHandleView(newPairs->m_a)->m_type][hkHandleView(newPairs->m_b)->m_type]
                    ->addCollisionPair(*newPairs);
            newPairs++;
        }
    }
    for (; newPairs < newEnd; newPairs++) {
        hkBool result;
        const hkCollidable* a = hkCollidableOfHandle(newPairs->m_a);
        const hkCollidable* b = hkCollidableOfHandle(newPairs->m_b);
        if (filter->isCollisionEnabled(&result, *a, *b)->m_bool)
            d->m_listeners[hkHandleView(newPairs->m_a)->m_type][hkHandleView(newPairs->m_b)->m_type]
                ->addCollisionPair(*newPairs);
    }
    for (; delPairs < delEnd; delPairs++)
        d->m_listeners[hkHandleView(delPairs->m_a)->m_type][hkHandleView(delPairs->m_b)->m_type]
            ->removeCollisionPair(*delPairs);
}

// The world's dispatcher constructor: the null listener, then every table
// entry pointing at it.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00206B20) hkTypedBroadPhaseDispatcher* __thiscall hkTypedBroadPhaseDispatcher_construct_00206B20(
    hkTypedBroadPhaseDispatcher* self) {
    hkTypedBroadPhaseDispatcherLayout* d = hkLayout(self);
    hkNullBroadPhaseListener* nullListener = new (d->m_nullListener) hkNullBroadPhaseListener;
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            d->m_listeners[i][j] = nullListener;
    return self;
}

// Quicksort (cdecl) of pairs[lo..hi] with the pair comparison; the second
// recursion is a loop. "pairs": eight pairs of the four handles at 0x40000100,
// some orders varying per seed.
// PON_TEST: args=0x40000100,{0|0|2},{7|7|5|1},0 ret=void use=handles argmask=0x00206B60:3:0xFF
// PON_TEST: poke=0x40000100:{0x4D000090|0x4D000010} poke=0x40000104:0x4D0000D0
// PON_TEST: poke=0x40000108:0x4D000010 poke=0x4000010C:{0x4D000050|0x4D0000D0}
// PON_TEST: poke=0x40000110:{0x4D000050|0x4D000090} poke=0x40000114:0x4D0000D0
// PON_TEST: poke=0x40000118:0x4D000010 poke=0x4000011C:0x4D000090
// PON_TEST: poke=0x40000120:{0x4D000090|0x4D000010} poke=0x40000124:{0x4D0000D0|0x4D000050}
// PON_TEST: poke=0x40000128:0x4D000010 poke=0x4000012C:0x4D000050
// PON_TEST: poke=0x40000130:{0x4D000050|0x4D000010} poke=0x40000134:0x4D000090
// PON_TEST: poke=0x40000138:0x4D000010 poke=0x4000013C:{0x4D0000D0|0x4D000090}
PON_FUNC(0x00206B60) void hkBroadPhaseHandlePair_quickSort_00206B60(hkBroadPhaseHandlePair* pairs, int lo, int hi,
                                                                    hkBroadPhaseHandlePairLess less) {
    for (;;) {
        int i = lo;
        int j = hi;
        hkBroadPhaseHandlePair pivot = pairs[(lo + hi) >> 1];
        do {
            while (less(pairs[i], pivot))
                i++;
            while (less(pivot, pairs[j]))
                j--;
            if (i <= j) {
                if (i != j) {
                    hkBroadPhaseHandlePair t = pairs[i];
                    pairs[i] = pairs[j];
                    pairs[j] = t;
                }
                i++;
                j--;
            }
        } while (i <= j);
        if (lo < j)
            hkBroadPhaseHandlePair_quickSort_00206B60(pairs, lo, j, less);
        if (i >= hi)
            return;
        lo = i;
    }
}

// Puts the smaller id first in every pair, then sorts the pairs (cdecl).
// hkdynamics.h declares it as hkBroadPhaseHandlePair_removeDuplicates_00206C30.
// PON_TEST: args=0x40000100,{0|1|4|4} ret=void use=handles argmask=0x00206B60:3:0xFF
// PON_TEST: poke=0x40000100:{0x4D000090|0x4D000010} poke=0x40000104:{0x4D000010|0x4D0000D0}
// PON_TEST: poke=0x40000108:{0x4D000050|0x4D000010} poke=0x4000010C:{0x4D000010|0x4D000090}
// PON_TEST: poke=0x40000110:0x4D0000D0 poke=0x40000114:{0x4D000050|0x4D000090}
// PON_TEST: poke=0x40000118:0x4D000010 poke=0x4000011C:0x4D000050
PON_FUNC(0x00206C30) void hkBroadPhaseHandlePair_sort_00206C30(hkBroadPhaseHandlePair* pairs, int n) {
    if (n == 0)
        return;
    for (int i = 0; i < n; i++) {
        void* a = pairs[i].m_a;
        void* b = pairs[i].m_b;
        if (hkHandleView(a)->m_id > hkHandleView(b)->m_id) {
            pairs[i].m_a = b;
            pairs[i].m_b = a;
        }
    }
    if (n > 1) {
        hkBroadPhaseHandlePairLess less = {0};
        hkBroadPhaseHandlePair_quickSort_00206B60(pairs, 0, n - 1, less);
    }
}
