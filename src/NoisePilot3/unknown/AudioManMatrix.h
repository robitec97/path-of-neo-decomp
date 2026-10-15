// AudioManMatrix.h - CAudioManMatrix, the audio manager's 4x4 matrix (rows of
// x, y, z, w; points transform as row vectors: p' = p * M).
//
// Class name from RTTI (.?AVCAudioManMatrix@@, no base class, vftable
// 0x00297830: scalar deleting destructor, operator=). Like CAudioManVector it
// has NoisePilot3's class-level operators but no CHeapBase. Code:
// AudioManMatrix.cpp (0x000E338A-0x000E380B; file name after the class, a
// hypothesis). No messages: the method names are descriptive. The audio
// manager's front end builds the listener matrix with them (0x000EA7C7).
#pragma once
#include "NoisePilot3/unknown/NP3Instance.h"

class CAudioManMatrix {
public:
    CAudioManMatrix();                                                   // 0x000E3669: all zero
    // The temporaries of transpose() / multiply() are built inline (vptr and
    // sixteen zeros) where the out-of-line constructor calls setZero(); how
    // the source spelled that is a hypothesis.
    struct Zero {};
    explicit CAudioManMatrix(Zero) {
        for (s32 i = 0; i < 4; i++)
            for (s32 j = 0; j < 4; j++)
                m[i][j] = 0.0f;
    }
    // Inline (the scalar deleting destructor 0x000E33EF inlines it); its
    // out-of-line copy 0x000E338A is a generated function.
    virtual ~CAudioManMatrix();
    virtual CAudioManMatrix& operator=(const CAudioManMatrix& other);    // slot 1, 0x000E3391

    // Row `row` = (v.x, v.y, v.z, row == 3 ? 1 : 0).
    BOOL setRow(u32 row, const CAudioManVector* v);                      // 0x000E33B3
    BOOL setIdentity();                                                  // 0x000E340C
    BOOL setZero();                                                      // 0x000E346B
    // *out = (p, 1) * this (the w column is ignored).
    BOOL transformPoint(const CAudioManVector* p, CAudioManVector* out); // 0x000E34C2
    BOOL setRows(const CAudioManVector* r0, const CAudioManVector* r1, const CAudioManVector* r2,
                 const CAudioManVector* r3);                             // 0x000E359B
    // Identity with translation t.
    BOOL setTranslation(const CAudioManVector* t);                       // 0x000E35EA
    // Identity with translation -t.
    BOOL setInverseTranslation(const CAudioManVector* t);                // 0x000E3607
    BOOL transpose();                                                    // 0x000E3677
    // *out = this * other.
    BOOL multiply(const CAudioManMatrix* other, CAudioManMatrix* out);   // 0x000E3729

    NP3_CLASS_OPERATORS

    f32 m[4][4];   // 0x04
};
PON_SIZE(CAudioManMatrix, 0x44);
