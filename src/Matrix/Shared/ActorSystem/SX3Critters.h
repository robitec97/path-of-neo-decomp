// SX3Critters.h - Z:\M3\Code\Matrix\Shared\ActorSystem\SX3Critters.cpp
// (__FILE__ of the allocations in 0x000BBCA6, 0x000BF3B3, 0x000BF7FE, 0x000BF8B8).
//
// Flocks of ambient creatures drawn as instanced sprites (crows, rats) and the
// "Smith" swarms (Smith copies that fly, land and can be promoted to a real
// actor). Class names are original (RTTI): SX3Critter, SX3Critter_Crow,
// SX3Critter_Rat, SX3Critter_Smith, SX3Critter_Smithling, SX3CritterFlock;
// SX3CritterFlockManager and the methods GetFlock, DeleteFlock, UpdateAudio,
// GetRandomPointInTrigger, SetTargetBRP and TryActivateRealActor are named by
// RIMTRACE messages. Every other name is descriptive (hypothesis), field names
// come from what the code does with them.
#pragma once
#include <pon/pon.h>

#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

class SX3Critter;
class SX3CritterFlock;
class SX3HeightMap;
struct CritterActor;

// SX3Player.cpp's random generator (SXRandom, 4 bytes), as used here.
struct CritterRandom {
    u32 m_seed;
    u32 Range(u32 lo, u32 hi);           // 0x00047C56
    x87 FloatRange(f32 lo, f32 hi);      // 0x00047C7D: unrounded in ST0
};

// ---- growable arrays (SU_CommonFunctions.h) ------------------------------------------------
// The SU library's array: data, capacity, count; `new T[capacity]` at line 0x152
// of z:\m3\code\su\sumath\..\SU_CommonFunctions.h, released through the
// SU_SafeDelete instance 0x0016A70A.
void SU_SafeDelete_Critters_0016A70A(void** p);

template <class T>
struct SUArray {
    T* m_data;           // 0x00
    s32 m_capacity;      // 0x04
    s32 m_count;         // 0x08

    SUArray(s32 capacity);                 // per instance
    ~SUArray() { SU_SafeDelete_Critters_0016A70A((void**)&m_data); }
    void Add(T value);                     // per instance (by value)
};

// The pointer-element instance: all pointer arrays share one body (identical
// code folding), SUArray<void*>::SUArray at 0x000A8F5E (SX3Material.cpp).
struct SUPointerArrayBase;
SUPointerArrayBase* __thiscall SUPointerArray_Ctor_000A8F5E(void* self, s32 capacity);

template <class T>
struct SUPointerArray {
    T** m_data;          // 0x00
    s32 m_capacity;      // 0x04
    s32 m_count;         // 0x08

    inline SUPointerArray(s32 capacity) { SUPointerArray_Ctor_000A8F5E(this, capacity); }
    ~SUPointerArray() { SU_SafeDelete_Critters_0016A70A((void**)&m_data); }
};

// ---- per-kind tunables (.data 0x002D4C78 / 0x002D4C94 / 0x002D4CB0) -----------------------
struct SX3CritterParams {
    s32 m_00;            // 0x00: 10 for every kind (unused here)
    f32 m_04;            // 0x04
    f32 m_maxSpeed;      // 0x08: velocity clamp (SX3Critter_Smith::Update compares |v| with it)
    f32 m_0C;            // 0x0C: scales the neighbour avoidance (0x000BB879)
    f32 m_10;            // 0x10
    f32 m_turnRate;      // 0x14: scales the separation sum (0x000BC03C)
    f32 m_18;            // 0x18: animation speed scale (0x000BBB1A)
};
PON_SIZE(SX3CritterParams, 0x1C);

// ---- animations --------------------------------------------------------------------------
// One animation of a critter kind (0x20 bytes, constructor 0x000BB555): a range
// of sprite frames. Kinds (m_mode): 0 idle, 1 ?, 2 moving (picked by weight),
// 3 transition between two animations, 4 take-off (hypotheses).
struct SX3CritterAnim {
    s32 m_anim;          // 0x00: animation id (0x370E, 0x3611, ...)
    s32 m_frames;        // 0x04: frame count
    s32 m_start;         // 0x08: first frame (frames of the earlier entries)
    f32 m_weight;        // 0x0C: 1.0
    s32 m_to;            // 0x10: -1; transitions: the animation they lead to
    s32 m_from;          // 0x14: -1; transitions: the animation they leave
    s32 m_mode;          // 0x18: 2
    u8 m_hasTransition;  // 0x1C: 0; set on an animation that starts a transition
    u8 m_1D[3];

    SX3CritterAnim();    // 0x000BB555
};
PON_SIZE(SX3CritterAnim, 0x20);

// The animations of a flock (0x148 bytes): eight sets at 0x0030A040 (one per
// critter kind), each flock copies one.
class SX3CritterAnimSet {
public:
    s32 m_soundId;       // 0x00: 0x47 = none; matched against the critter sound table (UpdateAudio)
    s32 m_count;         // 0x04
    union {
        SX3CritterAnim m_anims[10];   // 0x08 (constructed with the vector constructor iterator)
    };

    SX3CritterAnimSet();                                     // 0x000BBE27
    s32 TotalFrames();                                       // 0x000BB631
    void Register(class SX3CritterAnimSink* sink);           // 0x000BB646
    void Add(s32 mode, s32 anim, s32 frames, f32 weight);    // 0x000BBE4A
    SX3CritterAnim* Find(s32 anim);                          // 0x000BBE88: the first one when missing
    SX3CritterAnim* FindTransition(s32 from, s32 to);        // 0x000BBEB7
    SX3CritterAnim* FindMode(s32 mode);                      // 0x000BBEE8
    SX3CritterAnim* PickWeighted(f32 r);                     // 0x000BBF0C
    void AddTransition(s32 from, s32 to, s32 anim, s32 frames);   // 0x000BCFD0
};
PON_SIZE(SX3CritterAnimSet, 0x148);

// The instanced sprite drawer (SX3FastInstanceDraw, SX3FastInstanceDraw.cpp;
// sgFastInstanceDraw vftable 0x002AD3E8) as this file uses it.
class SX3CritterAnimSink {
public:
    virtual ~SX3CritterAnimSink();                 // 0 (sgFastInstanceDraw: 0x0015FAE9)
    virtual void vf01();
    virtual void AddFrame(s32 index);              // 2
    virtual void Begin(s32 totalFrames, s32 soundId);   // 3
    virtual void End();                            // 4
    virtual void NextFrame();                      // 5
    virtual void BeginAnim(s32 anim);              // 6
    virtual void Draw(s32 frame, Mat4* matrix);    // 7

    u8 m_04[0xC - 0x4];
    SX3CritterAnimSet m_anims;     // 0x0C: the set it was registered with (compared by SX3CritterFlock::Spawn)
};

// ---- targets ------------------------------------------------------------------------------
// A place the flock flies to (0x20 bytes): a point, an actor or one of an
// actor's hardpoints ("BRP": body reference point).
struct SX3CritterTarget {
    CritterActor* m_actor;   // 0x00
    Vec3 m_pos;              // 0x04
    s32 m_brp;               // 0x10: hardpoint id, -1 = none
    f32 m_radius;            // 0x14
    s32 m_type;              // 0x18: 0 off, 1 point, 2 actor, 4 hardpoint
    s32 m_index;             // 0x1C: position in the flock's list

    // Inline (the out-of-line copy 0x000BBE1F serves the vector constructor iterator).
    SX3CritterTarget() { Clear(); }
    // Inline copy through the out-of-line assignment.
    SX3CritterTarget(const SX3CritterTarget& other) { *this = other; }
    SX3CritterTarget& operator=(const SX3CritterTarget& other); // 0x000BBDE8
    void Clear();                                               // 0x000BB7AD (keeps m_index)
    Vec3* GetPos(Vec3* result);                                 // 0x000BB71B (a Vec3 by value)
};
PON_SIZE(SX3CritterTarget, 0x20);

// ---- the critter ---------------------------------------------------------------------------
class SX3Critter {
public:
    SX3Critter(s32 kind, SX3CritterFlock* flock, const Vec3* pos);   // 0x000BD1C2
    virtual ~SX3Critter();                          // 0x000BD37C (slot 0: 0x000BECC9)
    virtual void Update();                          // 1: 0x000BDEEA
    virtual void Draw();                            // 2: 0x000BBB9F
    virtual void SetState(s32 state);               // 3: 0x000BB86C
    virtual const SX3CritterParams* GetParams() = 0;   // 4
    virtual void UpdateMatrix();                    // 5: 0x000BBBC9
    virtual void UpdateOrientation();               // 6: 0x000BC454
    virtual void Slot7() = 0;                       // 7: empty in every subclass (0x00023ECD)
    virtual void UpdateTarget();                    // 8: 0x000BED25
    virtual Vec3* GetPos(Vec3* result);             // 9: 0x0015790E (folded, another file): m_pos by value

    // Vec3 results are returned by value: the result pointer is explicit
    // because callers read it back from EAX (see GetTargetPos).
    Vec3* RandomDirection(Vec3* result);            // 0x000BB7E8
    Vec3* Cohesion(Vec3* result);                   // 0x000BB879 (EAX not set)
    Vec3* GetTargetPos(Vec3* result);               // 0x000BB9A4
    void SetMatrix(const Mat4* m, s32 unused);      // 0x000BBABB
    x87 AnimSpeed();                                // 0x000BBB1A
    void DrawIfVisible();                           // 0x000BBB37
    void PickWanderDirection();                     // 0x000BBF42
    bool AtTarget();                                // 0x000BBFA3
    Vec3* Separation(Vec3* result);                 // 0x000BC03C (EAX not set)
    Vec3* Seek(Vec3* result);                       // 0x000BC1FE
    void PlayAnim(s32 anim);                        // 0x000BC356
    void Animate();                                 // 0x000BC3B8
    void StartAnim();                               // 0x000BD390
    SX3CritterTarget* FindTarget(s32 index, bool forward);   // 0x000BD3B9
    void GatherNeighbours(f32 range);               // 0x000BCC62
    void FindNeighbours();                          // 0x000BD404: within the kind's maximum speed
    void Move();                                    // 0x000BD41C
    SX3CritterTarget* LastTarget();                 // 0x000BECE5
    SX3CritterTarget* NextTarget();                 // 0x000BECFB
    SX3CritterTarget* PrevTarget();                 // 0x000BED10
    void ResetToHome();                             // 0x000BFB70

    s32 m_pass;                    // 0x04: neighbour search pass that last took it
    s32 m_xIndex;                  // 0x08: index in the x-sorted list
    s32 m_zIndex;                  // 0x0C: index in the z-sorted list
    Vec3 m_pos;                    // 0x10
    Vec3 m_home;                   // 0x1C
    Vec3 m_velocity;               // 0x28
    Vec3 m_direction;              // 0x34: the last velocity direction
    Vec3 m_accel;                  // 0x40
    Vec3 m_goal;                   // 0x4C
    Vec3 m_58;                     // 0x58
    u8 m_64;                       // 0x64
    u8 m_pad65[3];
    SX3CritterTarget* m_target;    // 0x68
    u8 m_forward;                  // 0x6C: walks the target list forwards
    u8 m_pad6D[3];
    f32 m_70;                      // 0x70: 1.0
    f32 m_74;                      // 0x74: 1.0
    f32 m_targetDistance;          // 0x78
    f32 m_pitch;                   // 0x7C: degrees
    f32 m_heading;                 // 0x80: degrees
    u8 m_pad84[0x8C - 0x84];
    SX3CritterFlock* m_flock;      // 0x8C
    s32 m_state;                   // 0x90
    s32 m_kind;                    // 0x94: 0/1/3 crow, 2 rat, 4 smith, 5 smithling
    SUPointerArray<SX3Critter> m_neighbours;   // 0x98
    Mat4 m_matrix;                 // 0xA4
    SX3CritterAnim m_anim;         // 0xE4: the current animation
    s32 m_nextAnim;                // 0x104: -1
    s32 m_frame;                   // 0x108: -1 = finished
    f32 m_frameTime;               // 0x10C
    Vec3 m_wander;                 // 0x110
    SX3CritterAnim* m_after;       // 0x11C: the animation that follows the transition being played
};
PON_SIZE(SX3Critter, 0x120);
PON_OFFSET(SX3Critter, m_pos, 0x10);
PON_OFFSET(SX3Critter, m_target, 0x68);
PON_OFFSET(SX3Critter, m_flock, 0x8C);
PON_OFFSET(SX3Critter, m_neighbours, 0x98);
PON_OFFSET(SX3Critter, m_matrix, 0xA4);
PON_OFFSET(SX3Critter, m_anim, 0xE4);
PON_OFFSET(SX3Critter, m_wander, 0x110);
PON_OFFSET(SX3Critter, m_after, 0x11C);

class SX3Critter_Crow : public SX3Critter {
public:
    SX3Critter_Crow(SX3CritterFlock* flock, const Vec3* pos);   // 0x000BECAB
    virtual void Update();                          // 0x000BDFC1
    virtual void SetState(s32 state);               // 0x000BBC2A
    virtual const SX3CritterParams* GetParams();    // 0x000BBC24
    virtual void Slot7();                           // 0x00023ECD
};
PON_SIZE(SX3Critter_Crow, 0x120);

class SX3Critter_Rat : public SX3Critter {
public:
    SX3Critter_Rat(SX3CritterFlock* flock, const Vec3* pos);    // 0x000BE014
    virtual ~SX3Critter_Rat();                      // 0x000BF26E (folded with the other kinds')
    virtual void Update();                          // 0x000BE059
    virtual const SX3CritterParams* GetParams();    // 0x000BBC3C
    virtual void Slot7();                           // 0x00023ECD
    virtual Vec3* GetPos(Vec3* result);             // 0x000BBC42

    f32 m_ground;                  // 0x120: ground height
};
PON_SIZE(SX3Critter_Rat, 0x124);

class SX3Critter_Smith : public SX3Critter {
public:
    SX3Critter_Smith(SX3CritterFlock* flock, const Vec3* pos, s32 kind);   // 0x000BE07B
    virtual void Update();                          // 0x000BE0C1
    virtual const SX3CritterParams* GetParams();    // 0x000BBC71
    virtual void UpdateOrientation();               // 0x000BEEC7
    virtual void Slot7();                           // 0x00023ECD
    virtual Vec3* GetPos(Vec3* result);             // 0x000BBC77

    f32 m_ground;                  // 0x120: ground height
};
PON_SIZE(SX3Critter_Smith, 0x124);

class SX3Critter_Smithling : public SX3Critter_Smith {
public:
    SX3Critter_Smithling(SX3CritterFlock* flock, const Vec3* pos);   // 0x000BE353
    virtual void Update();                          // 0x000BE3B3
    virtual void UpdateTarget();                    // 0x000BF273

    s32 m_brp;                     // 0x124: hardpoint it sits on, -1 = free
    f32 m_moveTime;                // 0x128: time left to reach m_attach
    CritterActor* m_actor;         // 0x12C: the actor it sits on (NULL: the target's)
    Vec3 m_attach;                 // 0x130: offset in the hardpoint's frame
    Vec3 m_attachGoal;             // 0x13C
};
PON_SIZE(SX3Critter_Smithling, 0x148);

// ---- the flock ------------------------------------------------------------------------------
class SX3FastInstanceDraw;

class SX3CritterFlock {
public:
    SX3CritterFlock(const Vec3* pos);               // 0x000BE5F2
    virtual ~SX3CritterFlock();                     // 0x000BE74B (slot 0: 0x000BF397)
    virtual void Update(f32 scale, bool draw);      // 1: 0x000BFE1F
    virtual void Draw();                            // 2: 0x000BC979

    Vec3* GetRandomPointInTrigger(Vec3* result, struct CritterTrigger* trigger, f32 margin);   // 0x000BC618
    Vec3* PickTargetPoint(Vec3* result, const Vec3* current);   // 0x000BC79E: a random point target other than *current
    void SetGoals(const Vec3* goal);                // 0x000BC824
    void SetCritterStates(s32 state);               // 0x000BC85E
    void SetSpeed(f32 speed);                       // 0x000BC88C
    void UpdateSpawning();                          // 0x000BC90C
    void AddTarget(SX3CritterTarget& target);       // 0x000BE7B8: sets its index
    void SetTargetPoint(const Vec3* pos, bool on, f32 radius);         // 0x000BE7E2
    void SetTargetActor(CritterActor* actor, f32 radius, bool on);     // 0x000BE88E
    SX3CritterTarget* FindActorTarget();            // 0x000BE926
    void SetTargetBRP(CritterActor* actor, s32 brp, f32 radius, bool on);   // 0x000BE94B
    void SetTargetBRPGroup(CritterActor* actor, s32 group, f32 radius, bool on);   // 0x000BEA30
    void SetMode(s32 mode);                         // 0x000BEA75
    void Scatter(f32 a, f32 b);                     // 0x000BEAC0
    void SetAnimWeight(s32 anim, f32 weight);       // 0x000BEAE0
    bool Spawn(s32 kind, s32 count, Vec3 pos, f32 rate, struct CritterTrigger* trigger, f32 margin);  // 0x000BF3B3
    bool SpawnOnActor(s32 kind, s32 count, CritterActor* actor, s32 brp, f32 spread, Vec3 offset);  // 0x000BF672
    bool TryActivateRealActor();                    // 0x000BFB93
    bool PromoteNear(f32 range, struct CritterMarker* marker);   // 0x000BFDDE

    Vec3 m_centre;                 // 0x04: average critter position
    Vec3 m_pos;                    // 0x10
    Vec3 m_home;                   // 0x1C
    f32 m_spread;                  // 0x28: average distance (written, unused here)
    f32 m_2C;
    f32 m_30;
    f32 m_speed;                   // 0x34
    f32 m_38;
    f32 m_fastSpeed;               // 0x3C: above it the mode-0 animation (Smiths)
    f32 m_slowSpeed;               // 0x40: above it the mode-1 animation
    f32 m_damping;                 // 0x44
    f32 m_spawnTime;               // 0x48
    f32 m_spawnRate;               // 0x4C
    s32 m_active;                  // 0x50: critters updated and drawn
    f32 m_54;
    f32 m_fleeRange;               // 0x58
    f32 m_scatter;                 // 0x5C
    f32 m_scatterRange;            // 0x60
    f32 m_separationWeight;        // 0x64
    f32 m_cohesionWeight;          // 0x68
    u8 m_onGround;                 // 0x6C
    u8 m_6D;
    u8 m_pad6E[2];
    CritterRandom m_random;        // 0x70: seed 0x5287
    s32 m_mode;                    // 0x74: 5 initially
    s32 m_prevMode;                // 0x78
    s32 m_7C;
    struct CritterMarker* m_marker;   // 0x80: spawn marker of the real actor
    u32 m_84;
    SUPointerArray<SX3Critter> m_critters;   // 0x88
    SUArray<SX3CritterTarget> m_targets;     // 0x94
    SX3CritterAnimSet m_anims;               // 0xA0
    SX3CritterAnimSink* m_draw;    // 0x1E8: the SX3FastInstanceDraw (0x000A884D)
    f32 m_time;                    // 0x1EC
    f32 m_soundTime;               // 0x1F0
    u8 m_hidden;                   // 0x1F4
    u8 m_pad1F5[3];
};
PON_SIZE(SX3CritterFlock, 0x1F8);
PON_OFFSET(SX3CritterFlock, m_random, 0x70);
PON_OFFSET(SX3CritterFlock, m_critters, 0x88);
PON_OFFSET(SX3CritterFlock, m_targets, 0x94);
PON_OFFSET(SX3CritterFlock, m_anims, 0xA0);
PON_OFFSET(SX3CritterFlock, m_draw, 0x1E8);
PON_OFFSET(SX3CritterFlock, m_hidden, 0x1F4);

// ---- the manager (static functions, cdecl) ----------------------------------------------------
class SX3CritterFlockManager {
public:
    static SX3CritterFlock* GetFlock(s32 id, bool warn);           // 0x000BBDB7
    static void DeleteFlock(s32 id);                                // 0x000BC9A6
    static void UpdateAudio(f32 dt);                                // 0x000BF974
};
