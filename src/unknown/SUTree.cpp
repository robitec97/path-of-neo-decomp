// SUTree.cpp - the non-template red-black tree code (0x001177CE-0x00117B52),
// probably SU\SUTree.cpp (see SUTree.h for the evidence and what is hypothesis).
//
// Colours are tested against red (0) only, as the original does: a colour
// field holding any other value counts as black.
#include "SUTree.h"

// ---- test fixtures ----------------------------------------------------------------
// "tree": the tree object (`this`, 0x4F000100) with the root R at 0x4E000000 and
// 17 nodes of 0x20 bytes (left, right, parent, colour). Shape (colours vary per seed):
//
//              R
//         A          B
//     A1     A2     B1   B2
//   A1p [Ua] [Ub] A2p   Xe   Xf
//  Xa Xb     [Xg] Xd Xc
//
// Colours are 0 (red), 1 or 2 (both black to the code).
// R 0x4E000000, A 0x020, B 0x040, A1 0x060, A2 0x080, A1p 0x0A0, Xa 0x0C0, Xb 0x0E0,
// Ua 0x100 (A1.right or detached), A2p 0x120, Xc 0x140, Xd 0x160, Ub 0x180
// (A2.left or detached), B1 0x1A0, B2 0x1C0, Xe 0x1E0, Xf 0x200, Xg 0x220 (Ub.right or
// detached) (offsets from R).
// PON_FIXTURE tree: poke=0x4F000108:0x4E000000 poke=0x4F00010C:{0|5|17} poke=0x4F000110:{0|0x4D000000}
// PON_FIXTURE tree: poke=0x4E000000:0x4E000020 poke=0x4E000004:0x4E000040 poke=0x4E000008:0 poke=0x4E00000C:1
// PON_FIXTURE tree: poke=0x4E000020:0x4E000060 poke=0x4E000024:0x4E000080 poke=0x4E000028:0x4E000000
// PON_FIXTURE tree: poke=0x4E00002C:{1|0|2} poke=0x4E000040:0x4E0001A0 poke=0x4E000044:0x4E0001C0
// PON_FIXTURE tree: poke=0x4E000048:0x4E000000 poke=0x4E00004C:{1|0|2} poke=0x4E000060:0x4E0000A0
// PON_FIXTURE tree: poke=0x4E000064:{0|0x4E000100} poke=0x4E000068:0x4E000020 poke=0x4E00006C:{1|0|2}
// PON_FIXTURE tree: poke=0x4E000080:{0|0x4E000180} poke=0x4E000084:0x4E000120 poke=0x4E000088:0x4E000020
// PON_FIXTURE tree: poke=0x4E00008C:{1|0|2} poke=0x4E0000A0:0x4E0000C0 poke=0x4E0000A4:0x4E0000E0
// PON_FIXTURE tree: poke=0x4E0000A8:0x4E000060 poke=0x4E0000AC:{0|0|1|2} poke=0x4E0000C0:0 poke=0x4E0000C4:0
// PON_FIXTURE tree: poke=0x4E0000C8:0x4E0000A0 poke=0x4E0000CC:0 poke=0x4E0000E0:0 poke=0x4E0000E4:0
// PON_FIXTURE tree: poke=0x4E0000E8:0x4E0000A0 poke=0x4E0000EC:{0|1} poke=0x4E000100:0 poke=0x4E000104:0
// PON_FIXTURE tree: poke=0x4E000108:0x4E000060 poke=0x4E00010C:{1|0|2} poke=0x4E000120:0x4E000160
// PON_FIXTURE tree: poke=0x4E000124:0x4E000140 poke=0x4E000128:0x4E000080 poke=0x4E00012C:{0|0|1|2} poke=0x4E000140:0
// PON_FIXTURE tree: poke=0x4E000144:0 poke=0x4E000148:0x4E000120 poke=0x4E00014C:0 poke=0x4E000160:0 poke=0x4E000164:0
// PON_FIXTURE tree: poke=0x4E000168:0x4E000120 poke=0x4E00016C:{0|1} poke=0x4E000180:0 poke=0x4E000184:{0|0x4E000220}
// PON_FIXTURE tree: poke=0x4E000188:0x4E000080 poke=0x4E00018C:{1|0|2} poke=0x4E0001A0:0x4E0001E0 poke=0x4E0001A4:0
// PON_FIXTURE tree: poke=0x4E0001A8:0x4E000040 poke=0x4E0001AC:{0|1} poke=0x4E0001C0:0 poke=0x4E0001C4:0x4E000200
// PON_FIXTURE tree: poke=0x4E0001C8:0x4E000040 poke=0x4E0001CC:{0|1} poke=0x4E0001E0:0 poke=0x4E0001E4:0
// PON_FIXTURE tree: poke=0x4E0001E8:0x4E0001A0 poke=0x4E0001EC:0 poke=0x4E000200:0 poke=0x4E000204:0
// PON_FIXTURE tree: poke=0x4E000208:0x4E0001C0 poke=0x4E00020C:{0|1}
// PON_FIXTURE tree: poke=0x4E000220:0 poke=0x4E000224:0 poke=0x4E000228:0x4E000180 poke=0x4E00022C:{0|1}
// "rot": the rotations run for real.
// PON_FIXTURE rot: execute=0x001177CE,0x0011780A

// ---- rotations -----------------------------------------------------------------------
// x must have a right child (the nodes listed do; A1 and A2 may not, so they are
// left out of RotateLeft / RotateRight respectively).
// PON_TEST: conv=thiscall args={0x4E000000|0x4E000020|0x4E000040|0x4E000080|0x4E0000A0|0x4E000120|0x4E0001C0}
// PON_TEST: ret=void seeds=128 use=tree
PON_FUNC(0x001177CE) void SUTreeBase::RotateLeft(SUTreeNode* x) {
    SUTreeNode* y = x->right;
    x->right = y->left;
    if (y->left != NULL)
        y->left->parent = x;
    y->parent = x->parent;
    if (x->parent == NULL)
        m_root = y;
    else if (x == x->parent->left)
        x->parent->left = y;
    else
        x->parent->right = y;
    y->left = x;
    x->parent = y;
}

// PON_TEST: conv=thiscall args={0x4E000000|0x4E000020|0x4E000040|0x4E000060|0x4E0000A0|0x4E000120|0x4E0001A0}
// PON_TEST: ret=void seeds=128 use=tree
PON_FUNC(0x0011780A) void SUTreeBase::RotateRight(SUTreeNode* x) {
    SUTreeNode* y = x->left;
    x->left = y->right;
    if (y->right != NULL)
        y->right->parent = x;
    y->parent = x->parent;
    if (x->parent == NULL)
        m_root = y;
    else if (x == x->parent->right)
        x->parent->right = y;
    else
        x->parent->left = y;
    y->right = x;
    x->parent = y;
}

// ---- iteration -------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr seeds=128 use=tree
// PON_TEST: this={0x4E000000|0x4E000020|0x4E000040|0x4E000060|0x4E0000A0|0x4E0000C0|0x4E0000E0|0x4E000100|0x4E000140|0x4E000180|0x4E000200}
PON_FUNC(0x00117848) SUTreeNode* SUTreeNode::Next() {
    SUTreeNode* n = right;
    if (n != NULL) {
        while (n->left != NULL)
            n = n->left;
        return n;
    }
    SUTreeNode* x = this;
    SUTreeNode* p = parent;
    while (p != NULL && x == p->right) {
        x = p;
        p = p->parent;
    }
    return p;
}

// ---- insertion -------------------------------------------------------------------------
// Restores the red-black properties after x was linked as a red leaf.
// PON_TEST: conv=thiscall ret=void seeds=512 use=tree use=rot
// PON_TEST: args={0x4E000000|0x4E0000A0|0x4E0000C0|0x4E0000E0|0x4E000100|0x4E000120|0x4E000140|0x4E000160|0x4E000180|0x4E0001A0|0x4E0001C0|0x4E0001E0|0x4E000200}
PON_FUNC(0x0011786C) void SUTreeBase::InsertFixup(SUTreeNode* x) {
    while (x != m_root && x->parent->colour == SUTREE_RED) {
        SUTreeNode* p = x->parent;
        SUTreeNode* g = p->parent;
        if (p == g->left) {
            SUTreeNode* uncle = g->right;
            if (uncle != NULL && uncle->colour == SUTREE_RED) {
                x->parent->colour = SUTREE_BLACK;
                uncle->colour = SUTREE_BLACK;
                x->parent->parent->colour = SUTREE_RED;
                x = x->parent->parent;
            } else {
                if (x == p->right) {
                    x = p;
                    RotateLeft(x);
                }
                x->parent->colour = SUTREE_BLACK;
                x->parent->parent->colour = SUTREE_RED;
                RotateRight(x->parent->parent);
            }
        } else {
            SUTreeNode* uncle = g->left;
            if (uncle != NULL && uncle->colour == SUTREE_RED) {
                x->parent->colour = SUTREE_BLACK;
                uncle->colour = SUTREE_BLACK;
                x->parent->parent->colour = SUTREE_RED;
                x = x->parent->parent;
            } else {
                if (x == p->left) {
                    x = p;
                    RotateRight(x);
                }
                x->parent->colour = SUTREE_BLACK;
                x->parent->parent->colour = SUTREE_RED;
                RotateLeft(x->parent->parent);
            }
        }
    }
    m_root->colour = SUTREE_BLACK;
}

// ---- removal -----------------------------------------------------------------------------
// The usual delete fix-up, except that a missing sibling simply moves x up.
// PON_TEST: conv=thiscall ret=void seeds=512 use=tree use=rot
// PON_TEST: args={0x4E000000|0x4E000020|0x4E000040|0x4E000060|0x4E000080|0x4E0000A0|0x4E0000C0|0x4E0000E0|0x4E000100|0x4E000120|0x4E000140|0x4E000160|0x4E000180|0x4E0001A0|0x4E0001C0|0x4E0001E0|0x4E000200}
PON_FUNC(0x00117933) void SUTreeBase::RemoveFixup(SUTreeNode* x) {
    while (x != m_root && x->colour != SUTREE_RED) {
        if (x == x->parent->left) {
            SUTreeNode* w = x->parent->right;
            if (w != NULL) {
                if (w->colour == SUTREE_RED) {
                    w->colour = SUTREE_BLACK;
                    x->parent->colour = SUTREE_RED;
                    RotateLeft(x->parent);
                    w = x->parent->right;
                }
                if (w != NULL) {
                    if ((w->left == NULL || w->left->colour != SUTREE_RED) &&
                        (w->right == NULL || w->right->colour != SUTREE_RED)) {
                        w->colour = SUTREE_RED;
                    } else {
                        if (w->right == NULL || w->right->colour != SUTREE_RED) {
                            w->left->colour = SUTREE_BLACK;
                            w->colour = SUTREE_RED;
                            RotateRight(w);
                            w = x->parent->right;
                        }
                        w->colour = x->parent->colour;
                        x->parent->colour = SUTREE_BLACK;
                        w->right->colour = SUTREE_BLACK;
                        RotateLeft(x->parent);
                        x = m_root;
                        continue;
                    }
                }
            }
            x = x->parent;
        } else {
            SUTreeNode* w = x->parent->left;
            if (w != NULL) {
                if (w->colour == SUTREE_RED) {
                    w->colour = SUTREE_BLACK;
                    x->parent->colour = SUTREE_RED;
                    RotateRight(x->parent);
                    w = x->parent->left;
                }
                if (w != NULL) {
                    if ((w->right == NULL || w->right->colour != SUTREE_RED) &&
                        (w->left == NULL || w->left->colour != SUTREE_RED)) {
                        w->colour = SUTREE_RED;
                    } else {
                        if (w->left == NULL || w->left->colour != SUTREE_RED) {
                            w->right->colour = SUTREE_BLACK;
                            w->colour = SUTREE_RED;
                            RotateLeft(w);
                            w = x->parent->left;
                        }
                        w->colour = x->parent->colour;
                        x->parent->colour = SUTREE_BLACK;
                        w->left->colour = SUTREE_BLACK;
                        RotateRight(x->parent);
                        x = m_root;
                        continue;
                    }
                }
            }
            x = x->parent;
        }
    }
    x->colour = SUTREE_BLACK;
}

// Replaces z by its in-order successor (or its only child), runs the fix-up
// from the replacement when z was black, and pushes z onto the free list.
// Unlike the textbook delete, the replacement keeps its own colour.
// PON_TEST: conv=thiscall ret=void seeds=512 use=tree execute=0x00117933 poke=0x4D000008:0x12345678
// PON_TEST: args={0x4E000000|0x4E000020|0x4E000040|0x4E000060|0x4E000080|0x4E0000A0|0x4E0000C0|0x4E0000E0|0x4E000100|0x4E000120|0x4E000140|0x4E000160|0x4E000180|0x4E0001A0|0x4E0001C0|0x4E0001E0|0x4E000200|0x4E000220}
PON_FUNC(0x00117A8D) void SUTreeBase::Remove(SUTreeNode* z) {
    SUTreeNode* y;
    SUTreeNode* yParent = NULL;
    if (z->left == NULL) {
        y = z->right;
    } else if (z->right == NULL) {
        y = z->left;
    } else {
        y = z->right;
        while (y->left != NULL) {
            yParent = y;
            y = y->left;
        }
    }
    if (y != NULL) {
        if (yParent != NULL) {
            yParent->left = y->right;
            if (y->right != NULL)
                y->right->parent = yParent;
        }
        if (z->left != NULL && z->left != y) {
            y->left = z->left;
            if (y->left != NULL)
                y->left->parent = y;
        }
        if (z->right != NULL && z->right != y) {
            y->right = z->right;
            if (y->right != NULL)
                y->right->parent = y;
        }
    }
    if (z->parent != NULL) {
        if (y != NULL)
            y->parent = z->parent;
        if (z->parent->left == z)
            z->parent->left = y;
        else
            z->parent->right = y;
    } else {
        if (y != NULL)
            y->parent = NULL;
        m_root = y;
    }
    if (z->colour != SUTREE_RED && y != NULL)
        RemoveFixup(y);
    z->parent = NULL;
    z->right = m_free;
    if (m_free != NULL)
        m_free->parent = z;
    m_count--;
    m_free = z;
}
