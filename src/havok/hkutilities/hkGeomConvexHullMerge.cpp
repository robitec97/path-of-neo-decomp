// hkGeomConvexHullMerge.cpp - Havok library: the convex hull builder's merge of
// two hulls (0x001B7E90-0x001B8B89, 0x001B90B0, 0x001BA550-0x001BA7A6,
// 0x001BAA60-0x001BC3EF). See hkGeometryUtility.h.
//
// The merge (0x001BB940) wraps a band of triangles around the two hulls, gift
// wrapping style: it starts from a bridge edge (0x001B8640: an edge between the
// hulls with every point on one side of a plane through it) and grows lists of
// candidate triangles (0x001B90B0), each from its parent, choosing the next
// vertex of either hull by the angle of its plane around the current edge
// (0x001BB6C0 / 0x001B8860). When a candidate closes the band (0x001BB7E0), the
// edges of both hulls are classified by the band (0x001BB350: m_info 3 on the
// seam, 1 kept, 2 kept seam edge) and the kept edges plus the band's new edges
// form the merged hull (0x001BAA60). Hulls of one or two points are merged
// directly (0x001B7E90). Names are descriptive (hypotheses).
#include "havok/hkutilities/hkGeometryUtility.h"

// ---- data ------------------------------------------------------------------------------------
// An edge of the band (16 bytes; the wrap's closing candidates give the two
// edges, 0x001BAA60 fills in the rest before it rewires the edges).
struct hkGeomBridge {
    hkGeomEdge* m_edgeA;    // 0x00: an edge of the left hull (then its copy in the merged hull, or NULL)
    hkGeomEdge* m_edgeB;    // 0x04: an edge of the right hull (then the copy of its twin, or NULL)
    u16 m_vertexA;          // 0x08: m_edgeA's vertex
    u16 m_0A;
    u16 m_vertexANext;      // 0x0C: the vertex of m_edgeA's next edge
    u16 m_vertexB;          // 0x0E: m_edgeB's vertex
};
PON_SIZE(hkGeomBridge, 0x10);

// The candidates of one wrap step: in place for 16, allocated on the memory
// manager's stack (0x150 bytes: the 0x14C of the object rounded up to 16).
struct hkGeomWrapList : public hkInplaceArray<hkGeomWrapCandidate, 16> {};
PON_SIZE(hkGeomWrapList, 0x14C);

// ---- test fixtures ------------------------------------------------------------------------------
// The memory manager (pool vftable 0x002B045C; its slots are stubbed calls).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "points": 16 points at 0x4D000000 (w 0): 0-7 the unit cube (bit 0 x, bit 1 y,
// bit 2 z), 8 an apex (0.5, 0.5, 2), 9 the cube's center, 10 (2, 0, 0), 11 a
// duplicate of 0, 12 (0.25, 0.75, -0.3), 13 (-0.4, 0.1, 0.9), 14 (3, 0, 0),
// 15 (1.5, 0, 0) (0, 1, 15, 10, 14 lie on the x axis).
// PON_FIXTURE points: poke=0x4D000000:0x00000000 poke=0x4D000004:0x00000000 poke=0x4D000008:0x00000000
// PON_FIXTURE points: poke=0x4D00000C:0x00000000 poke=0x4D000010:0x3F800000 poke=0x4D000014:0x00000000
// PON_FIXTURE points: poke=0x4D000018:0x00000000 poke=0x4D00001C:0x00000000 poke=0x4D000020:0x00000000
// PON_FIXTURE points: poke=0x4D000024:0x3F800000 poke=0x4D000028:0x00000000 poke=0x4D00002C:0x00000000
// PON_FIXTURE points: poke=0x4D000030:0x3F800000 poke=0x4D000034:0x3F800000 poke=0x4D000038:0x00000000
// PON_FIXTURE points: poke=0x4D00003C:0x00000000 poke=0x4D000040:0x00000000 poke=0x4D000044:0x00000000
// PON_FIXTURE points: poke=0x4D000048:0x3F800000 poke=0x4D00004C:0x00000000 poke=0x4D000050:0x3F800000
// PON_FIXTURE points: poke=0x4D000054:0x00000000 poke=0x4D000058:0x3F800000 poke=0x4D00005C:0x00000000
// PON_FIXTURE points: poke=0x4D000060:0x00000000 poke=0x4D000064:0x3F800000 poke=0x4D000068:0x3F800000
// PON_FIXTURE points: poke=0x4D00006C:0x00000000 poke=0x4D000070:0x3F800000 poke=0x4D000074:0x3F800000
// PON_FIXTURE points: poke=0x4D000078:0x3F800000 poke=0x4D00007C:0x00000000 poke=0x4D000080:0x3F000000
// PON_FIXTURE points: poke=0x4D000084:0x3F000000 poke=0x4D000088:0x40000000 poke=0x4D00008C:0x00000000
// PON_FIXTURE points: poke=0x4D000090:0x3F000000 poke=0x4D000094:0x3F000000 poke=0x4D000098:0x3F000000
// PON_FIXTURE points: poke=0x4D00009C:0x00000000 poke=0x4D0000A0:0x40000000 poke=0x4D0000A4:0x00000000
// PON_FIXTURE points: poke=0x4D0000A8:0x00000000 poke=0x4D0000AC:0x00000000 poke=0x4D0000B0:0x00000000
// PON_FIXTURE points: poke=0x4D0000B4:0x00000000 poke=0x4D0000B8:0x00000000 poke=0x4D0000BC:0x00000000
// PON_FIXTURE points: poke=0x4D0000C0:0x3E800000 poke=0x4D0000C4:0x3F400000 poke=0x4D0000C8:0xBE99999A
// PON_FIXTURE points: poke=0x4D0000CC:0x00000000 poke=0x4D0000D0:0xBECCCCCD poke=0x4D0000D4:0x3DCCCCCD
// PON_FIXTURE points: poke=0x4D0000D8:0x3F666666 poke=0x4D0000DC:0x00000000 poke=0x4D0000E0:0x40400000
// PON_FIXTURE points: poke=0x4D0000E4:0x00000000 poke=0x4D0000E8:0x00000000 poke=0x4D0000EC:0x00000000
// PON_FIXTURE points: poke=0x4D0000F0:0x3FC00000 poke=0x4D0000F4:0x00000000 poke=0x4D0000F8:0x00000000
// PON_FIXTURE points: poke=0x4D0000FC:0x00000000

// "ltri": a hull at 0x40000100 over the points, the triangle 0, 1, 3 in
// setTriangle's layout (edges in place at 0x40000110; m_info per edge varies).
// PON_FIXTURE ltri: poke=0x40000100:0x4D000000 poke=0x40000104:0x40000110 poke=0x40000108:6 poke=0x4000010C:0x80000080
// PON_FIXTURE ltri: poke=0x40000110:0x00010000 poke=0x40000114:{0x00010002|0x00020002|0x00000002}
// PON_FIXTURE ltri: poke=0x40000118:0x00000001 poke=0x4000011C:{0x00010005|0x00030005|0x00000005|0x00020005}
// PON_FIXTURE ltri: poke=0x40000120:0x00030001 poke=0x40000124:{0x00020004|0x00010004}
// PON_FIXTURE ltri: poke=0x40000128:0x00020003 poke=0x4000012C:{0x00030001|0x00010001|0x00000001}
// PON_FIXTURE ltri: poke=0x40000130:0x00050003 poke=0x40000134:{0x00000000|0x00020000|0x00010000|0x00030000}
// PON_FIXTURE ltri: poke=0x40000138:0x00040000 poke=0x4000013C:{0x00010003|0x00020003}

// "prism": the triangles 0, 1, 3 (left, 0x40000100) and 4, 5, 7 (right,
// 0x40100100) with the marks of a classified band (1 kept, 2 kept seam edge,
// 0 / 3 dropped): left e0 1, e1 1, e2 2, e3 2, e4 1, e5 3; right f0 1, f1 2,
// f2 1, f3 0, f4 2, f5 1.
// PON_FIXTURE prism: poke=0x40000100:0x4D000000 poke=0x40000104:0x40000110 poke=0x40000108:6 poke=0x4000010C:0x80000080
// PON_FIXTURE prism: poke=0x40000110:0x00010000 poke=0x40000114:0x00010002 poke=0x40000118:0x00000001 poke=0x4000011C:0x00010005
// PON_FIXTURE prism: poke=0x40000120:0x00030001 poke=0x40000124:0x00020004 poke=0x40000128:0x00020003 poke=0x4000012C:0x00020001
// PON_FIXTURE prism: poke=0x40000130:0x00050003 poke=0x40000134:0x00010000 poke=0x40000138:0x00040000 poke=0x4000013C:0x00030003
// PON_FIXTURE prism: poke=0x40100100:0x4D000000 poke=0x40100104:0x40100110 poke=0x40100108:6 poke=0x4010010C:0x80000080
// PON_FIXTURE prism: poke=0x40100110:0x00010004 poke=0x40100114:0x00010002 poke=0x40100118:0x00000005 poke=0x4010011C:0x00020005
// PON_FIXTURE prism: poke=0x40100120:0x00030005 poke=0x40100124:0x00010004 poke=0x40100128:0x00020007 poke=0x4010012C:0x00000001
// PON_FIXTURE prism: poke=0x40100130:0x00050007 poke=0x40100134:0x00020000 poke=0x40100138:0x00040004 poke=0x4010013C:0x00010003
// The memory manager's stack (inline allocations; the initial buffer's data -1).
// PON_FIXTURE stackmem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C poke=0x4E000008:0x4D800000
// PON_FIXTURE stackmem: poke=0x4E00000C:0x2000 poke=0x4E000014:0xFFFFFFFF

// "probes": points around the edge 0 - 1 (x axis) for the wrap angle (with the
// direction (0, 1, 0) the cosine is -p.y, the sine -p.z of the unit p): on the
// edge, 1e-9 off it, every quadrant, the quadrant borders, near the axes
// (5e-8 / 5e-7 off), general points, a point whose squared sine plus cosine
// is below 4e-6 only unrounded. "dirs": (0, 1, 0), (0, 0.6, 0.8).
// PON_FIXTURE probes: poke=0x40500000:0x40000000 poke=0x40500004:0x00000000 poke=0x40500008:0x00000000
// PON_FIXTURE probes: poke=0x4050000C:0x00000000 poke=0x40500010:0x40000000 poke=0x40500014:0x00000000
// PON_FIXTURE probes: poke=0x40500018:0x3089705F poke=0x4050001C:0x00000000 poke=0x40500020:0x00000000
// PON_FIXTURE probes: poke=0x40500024:0xBF800000 poke=0x40500028:0xBDCCCCCD poke=0x4050002C:0x00000000
// PON_FIXTURE probes: poke=0x40500030:0x00000000 poke=0x40500034:0x3F800000 poke=0x40500038:0xBDCCCCCD
// PON_FIXTURE probes: poke=0x4050003C:0x00000000 poke=0x40500040:0x00000000 poke=0x40500044:0x00000000
// PON_FIXTURE probes: poke=0x40500048:0x3F800000 poke=0x4050004C:0x00000000 poke=0x40500050:0x00000000
// PON_FIXTURE probes: poke=0x40500054:0x00000000 poke=0x40500058:0xBF800000 poke=0x4050005C:0x00000000
// PON_FIXTURE probes: poke=0x40500060:0x00000000 poke=0x40500064:0xBF000000 poke=0x40500068:0xBF4CCCCD
// PON_FIXTURE probes: poke=0x4050006C:0x00000000 poke=0x40500070:0x00000000 poke=0x40500074:0x3F000000
// PON_FIXTURE probes: poke=0x40500078:0xBF4CCCCD poke=0x4050007C:0x00000000 poke=0x40500080:0x00000000
// PON_FIXTURE probes: poke=0x40500084:0x3F000000 poke=0x40500088:0x3F4CCCCD poke=0x4050008C:0x00000000
// PON_FIXTURE probes: poke=0x40500090:0x00000000 poke=0x40500094:0xB356BF95 poke=0x40500098:0xBF800000
// PON_FIXTURE probes: poke=0x4050009C:0x00000000 poke=0x405000A0:0x00000000 poke=0x405000A4:0xB50637BD
// PON_FIXTURE probes: poke=0x405000A8:0xBF800000 poke=0x405000AC:0x00000000 poke=0x405000B0:0x00000000
// PON_FIXTURE probes: poke=0x405000B4:0xBA83126F poke=0x405000B8:0x3F800000 poke=0x405000BC:0x00000000
// PON_FIXTURE probes: poke=0x405000C0:0x3E99999A poke=0x405000C4:0x3E4CCCCD poke=0x405000C8:0xBF333333
// PON_FIXTURE probes: poke=0x405000CC:0x00000000 poke=0x405000D0:0x3F800000 poke=0x405000D4:0x3F800000
// PON_FIXTURE probes: poke=0x405000D8:0x3F800000 poke=0x405000DC:0x00000000
// PON_FIXTURE probes: poke=0x405000E0:0x3F800000 poke=0x405000E4:0x3A165A5B poke=0x405000E8:0x3AFB2249 poke=0x405000EC:0
// PON_FIXTURE dirs: poke=0x40600000:0x00000000 poke=0x40600004:0x3F800000 poke=0x40600008:0x00000000
// PON_FIXTURE dirs: poke=0x4060000C:0x00000000 poke=0x40600010:0x00000000 poke=0x40600014:0x3F19999A
// PON_FIXTURE dirs: poke=0x40600018:0x3F4CCCCD poke=0x4060001C:0x00000000

// "ties66": an angle list of 66 prism edges at the same angle 1 (0x40300200,
// data 0x40800000): more ties than the 64 in place.
// PON_FIXTURE ties66: poke=0x40300200:0x40800000 poke=0x40300204:66 poke=0x40300208:0x80000050
// PON_FIXTURE ties66: poke=0x40800000:0x40000110 poke=0x40800004:0x3F800000 poke=0x40800008:0x40000118
// PON_FIXTURE ties66: poke=0x4080000C:0x3F800000 poke=0x40800010:0x40000120 poke=0x40800014:0x3F800000
// PON_FIXTURE ties66: poke=0x40800018:0x40000128 poke=0x4080001C:0x3F800000 poke=0x40800020:0x40000130
// PON_FIXTURE ties66: poke=0x40800024:0x3F800000 poke=0x40800028:0x40000138 poke=0x4080002C:0x3F800000
// PON_FIXTURE ties66: poke=0x40800030:0x40000110 poke=0x40800034:0x3F800000 poke=0x40800038:0x40000118
// PON_FIXTURE ties66: poke=0x4080003C:0x3F800000 poke=0x40800040:0x40000120 poke=0x40800044:0x3F800000
// PON_FIXTURE ties66: poke=0x40800048:0x40000128 poke=0x4080004C:0x3F800000 poke=0x40800050:0x40000130
// PON_FIXTURE ties66: poke=0x40800054:0x3F800000 poke=0x40800058:0x40000138 poke=0x4080005C:0x3F800000
// PON_FIXTURE ties66: poke=0x40800060:0x40000110 poke=0x40800064:0x3F800000 poke=0x40800068:0x40000118
// PON_FIXTURE ties66: poke=0x4080006C:0x3F800000 poke=0x40800070:0x40000120 poke=0x40800074:0x3F800000
// PON_FIXTURE ties66: poke=0x40800078:0x40000128 poke=0x4080007C:0x3F800000 poke=0x40800080:0x40000130
// PON_FIXTURE ties66: poke=0x40800084:0x3F800000 poke=0x40800088:0x40000138 poke=0x4080008C:0x3F800000
// PON_FIXTURE ties66: poke=0x40800090:0x40000110 poke=0x40800094:0x3F800000 poke=0x40800098:0x40000118
// PON_FIXTURE ties66: poke=0x4080009C:0x3F800000 poke=0x408000A0:0x40000120 poke=0x408000A4:0x3F800000
// PON_FIXTURE ties66: poke=0x408000A8:0x40000128 poke=0x408000AC:0x3F800000 poke=0x408000B0:0x40000130
// PON_FIXTURE ties66: poke=0x408000B4:0x3F800000 poke=0x408000B8:0x40000138 poke=0x408000BC:0x3F800000
// PON_FIXTURE ties66: poke=0x408000C0:0x40000110 poke=0x408000C4:0x3F800000 poke=0x408000C8:0x40000118
// PON_FIXTURE ties66: poke=0x408000CC:0x3F800000 poke=0x408000D0:0x40000120 poke=0x408000D4:0x3F800000
// PON_FIXTURE ties66: poke=0x408000D8:0x40000128 poke=0x408000DC:0x3F800000 poke=0x408000E0:0x40000130
// PON_FIXTURE ties66: poke=0x408000E4:0x3F800000 poke=0x408000E8:0x40000138 poke=0x408000EC:0x3F800000
// PON_FIXTURE ties66: poke=0x408000F0:0x40000110 poke=0x408000F4:0x3F800000 poke=0x408000F8:0x40000118
// PON_FIXTURE ties66: poke=0x408000FC:0x3F800000 poke=0x40800100:0x40000120 poke=0x40800104:0x3F800000
// PON_FIXTURE ties66: poke=0x40800108:0x40000128 poke=0x4080010C:0x3F800000 poke=0x40800110:0x40000130
// PON_FIXTURE ties66: poke=0x40800114:0x3F800000 poke=0x40800118:0x40000138 poke=0x4080011C:0x3F800000
// PON_FIXTURE ties66: poke=0x40800120:0x40000110 poke=0x40800124:0x3F800000 poke=0x40800128:0x40000118
// PON_FIXTURE ties66: poke=0x4080012C:0x3F800000 poke=0x40800130:0x40000120 poke=0x40800134:0x3F800000
// PON_FIXTURE ties66: poke=0x40800138:0x40000128 poke=0x4080013C:0x3F800000 poke=0x40800140:0x40000130
// PON_FIXTURE ties66: poke=0x40800144:0x3F800000 poke=0x40800148:0x40000138 poke=0x4080014C:0x3F800000
// PON_FIXTURE ties66: poke=0x40800150:0x40000110 poke=0x40800154:0x3F800000 poke=0x40800158:0x40000118
// PON_FIXTURE ties66: poke=0x4080015C:0x3F800000 poke=0x40800160:0x40000120 poke=0x40800164:0x3F800000
// PON_FIXTURE ties66: poke=0x40800168:0x40000128 poke=0x4080016C:0x3F800000 poke=0x40800170:0x40000130
// PON_FIXTURE ties66: poke=0x40800174:0x3F800000 poke=0x40800178:0x40000138 poke=0x4080017C:0x3F800000
// PON_FIXTURE ties66: poke=0x40800180:0x40000110 poke=0x40800184:0x3F800000 poke=0x40800188:0x40000118
// PON_FIXTURE ties66: poke=0x4080018C:0x3F800000 poke=0x40800190:0x40000120 poke=0x40800194:0x3F800000
// PON_FIXTURE ties66: poke=0x40800198:0x40000128 poke=0x4080019C:0x3F800000 poke=0x408001A0:0x40000130
// PON_FIXTURE ties66: poke=0x408001A4:0x3F800000 poke=0x408001A8:0x40000138 poke=0x408001AC:0x3F800000
// PON_FIXTURE ties66: poke=0x408001B0:0x40000110 poke=0x408001B4:0x3F800000 poke=0x408001B8:0x40000118
// PON_FIXTURE ties66: poke=0x408001BC:0x3F800000 poke=0x408001C0:0x40000120 poke=0x408001C4:0x3F800000
// PON_FIXTURE ties66: poke=0x408001C8:0x40000128 poke=0x408001CC:0x3F800000 poke=0x408001D0:0x40000130
// PON_FIXTURE ties66: poke=0x408001D4:0x3F800000 poke=0x408001D8:0x40000138 poke=0x408001DC:0x3F800000
// PON_FIXTURE ties66: poke=0x408001E0:0x40000110 poke=0x408001E4:0x3F800000 poke=0x408001E8:0x40000118
// PON_FIXTURE ties66: poke=0x408001EC:0x3F800000 poke=0x408001F0:0x40000120 poke=0x408001F4:0x3F800000
// PON_FIXTURE ties66: poke=0x408001F8:0x40000128 poke=0x408001FC:0x3F800000 poke=0x40800200:0x40000130
// PON_FIXTURE ties66: poke=0x40800204:0x3F800000 poke=0x40800208:0x40000138 poke=0x4080020C:0x3F800000

// "tetra": the tetrahedron 0, 1, 2, 4 as a closed half-edge hull at 0x40A00100
// (faces 0-2-1, 0-1-4, 0-4-2, 1-2-4; edges h0..h11 in place at 0x40A00110,
// three per face; marks 0).
// PON_FIXTURE tetra: poke=0x40A00100:0x4D000000 poke=0x40A00104:0x40A00110 poke=0x40A00108:12 poke=0x40A0010C:0x80000080
// PON_FIXTURE tetra: poke=0x40A00110:0x00080000 poke=0x40A00114:0x00000001 poke=0x40A00118:0x00090002 poke=0x40A0011C:0x00000002
// PON_FIXTURE tetra: poke=0x40A00120:0x00030001 poke=0x40A00124:0x00000000 poke=0x40A00128:0x00020000 poke=0x40A0012C:0x00000004
// PON_FIXTURE tetra: poke=0x40A00130:0x000B0001 poke=0x40A00134:0x00000005 poke=0x40A00138:0x00060004 poke=0x40A0013C:0x00000003
// PON_FIXTURE tetra: poke=0x40A00140:0x00050000 poke=0x40A00144:0x00000007 poke=0x40A00148:0x000A0004 poke=0x40A0014C:0x00000008
// PON_FIXTURE tetra: poke=0x40A00150:0x00000002 poke=0x40A00154:0x00000006 poke=0x40A00158:0x00010001 poke=0x40A0015C:0x0000000A
// PON_FIXTURE tetra: poke=0x40A00160:0x00070002 poke=0x40A00164:0x0000000B poke=0x40A00168:0x00040004 poke=0x40A0016C:0x00000009
// The builder's tolerances at 0x40700100 (m_08 4e-6, m_0C 1e-6, m_30 2e-5).
// PON_FIXTURE tol: poke=0x40700108:0x368637BD poke=0x4070010C:0x358637BD poke=0x40700130:0x37A7C5AC

// "fan": one edge array (0x40C00000, hull at 0x40C01000, 143 edges) with the
// tetrahedron's edges 0-11 (marks varying per seed) and a 130-edge face 12-141
// whose twins are all edge 142 (a one-edge face): flood filling that face
// pushes 130 entries (more than the 128 in place).
// PON_FIXTURE fan: poke=0x40C01000:0x4D000000 poke=0x40C01004:0x40C00000 poke=0x40C01008:143 poke=0x40C0100C:143
// PON_FIXTURE fan: poke=0x40C00000:0x00080000 poke=0x40C00004:{0x00000001|0x00000001|0x00010001|0x00020001|0x00030001}
// PON_FIXTURE fan: poke=0x40C00008:0x00090002 poke=0x40C0000C:{0x00000002|0x00010002|0x00030002} poke=0x40C00010:0x00030001
// PON_FIXTURE fan: poke=0x40C00014:{0x00000000|0x00000000|0x00020000} poke=0x40C00018:0x00020000
// PON_FIXTURE fan: poke=0x40C0001C:{0x00000004|0x00030004|0x00010004} poke=0x40C00020:0x000B0001
// PON_FIXTURE fan: poke=0x40C00024:{0x00000005|0x00020005} poke=0x40C00028:0x00060004
// PON_FIXTURE fan: poke=0x40C0002C:{0x00000003|0x00000003|0x00000003|0x00030003} poke=0x40C00030:0x00050000
// PON_FIXTURE fan: poke=0x40C00034:{0x00000007|0x00010007} poke=0x40C00038:0x000A0004
// PON_FIXTURE fan: poke=0x40C0003C:{0x00000008|0x00020008|0x00030008} poke=0x40C00040:0x00000002
// PON_FIXTURE fan: poke=0x40C00044:{0x00000006|0x00000006|0x00010006} poke=0x40C00048:0x00010001
// PON_FIXTURE fan: poke=0x40C0004C:{0x0000000A|0x0003000A} poke=0x40C00050:0x00070002
// PON_FIXTURE fan: poke=0x40C00054:{0x0000000B|0x0002000B|0x0000000B} poke=0x40C00058:0x00040004
// PON_FIXTURE fan: poke=0x40C0005C:{0x00000009|0x00010009|0x00030009|0x00020009} poke=0x40C00060:0x008E0000
// PON_FIXTURE fan: poke=0x40C00064:0x0000000D poke=0x40C00068:0x008E0000 poke=0x40C0006C:0x0000000E poke=0x40C00070:0x008E0000
// PON_FIXTURE fan: poke=0x40C00074:0x0000000F poke=0x40C00078:0x008E0000 poke=0x40C0007C:0x00000010 poke=0x40C00080:0x008E0000
// PON_FIXTURE fan: poke=0x40C00084:0x00000011 poke=0x40C00088:0x008E0000 poke=0x40C0008C:0x00000012 poke=0x40C00090:0x008E0000
// PON_FIXTURE fan: poke=0x40C00094:0x00000013 poke=0x40C00098:0x008E0000 poke=0x40C0009C:0x00000014 poke=0x40C000A0:0x008E0000
// PON_FIXTURE fan: poke=0x40C000A4:0x00000015 poke=0x40C000A8:0x008E0000 poke=0x40C000AC:0x00000016 poke=0x40C000B0:0x008E0000
// PON_FIXTURE fan: poke=0x40C000B4:0x00000017 poke=0x40C000B8:0x008E0000 poke=0x40C000BC:0x00000018 poke=0x40C000C0:0x008E0000
// PON_FIXTURE fan: poke=0x40C000C4:0x00000019 poke=0x40C000C8:0x008E0000 poke=0x40C000CC:0x0000001A poke=0x40C000D0:0x008E0000
// PON_FIXTURE fan: poke=0x40C000D4:0x0000001B poke=0x40C000D8:0x008E0000 poke=0x40C000DC:0x0000001C poke=0x40C000E0:0x008E0000
// PON_FIXTURE fan: poke=0x40C000E4:0x0000001D poke=0x40C000E8:0x008E0000 poke=0x40C000EC:0x0000001E poke=0x40C000F0:0x008E0000
// PON_FIXTURE fan: poke=0x40C000F4:0x0000001F poke=0x40C000F8:0x008E0000 poke=0x40C000FC:0x00000020 poke=0x40C00100:0x008E0000
// PON_FIXTURE fan: poke=0x40C00104:0x00000021 poke=0x40C00108:0x008E0000 poke=0x40C0010C:0x00000022 poke=0x40C00110:0x008E0000
// PON_FIXTURE fan: poke=0x40C00114:0x00000023 poke=0x40C00118:0x008E0000 poke=0x40C0011C:0x00000024 poke=0x40C00120:0x008E0000
// PON_FIXTURE fan: poke=0x40C00124:0x00000025 poke=0x40C00128:0x008E0000 poke=0x40C0012C:0x00000026 poke=0x40C00130:0x008E0000
// PON_FIXTURE fan: poke=0x40C00134:0x00000027 poke=0x40C00138:0x008E0000 poke=0x40C0013C:0x00000028 poke=0x40C00140:0x008E0000
// PON_FIXTURE fan: poke=0x40C00144:0x00000029 poke=0x40C00148:0x008E0000 poke=0x40C0014C:0x0000002A poke=0x40C00150:0x008E0000
// PON_FIXTURE fan: poke=0x40C00154:0x0000002B poke=0x40C00158:0x008E0000 poke=0x40C0015C:0x0000002C poke=0x40C00160:0x008E0000
// PON_FIXTURE fan: poke=0x40C00164:0x0000002D poke=0x40C00168:0x008E0000 poke=0x40C0016C:0x0000002E poke=0x40C00170:0x008E0000
// PON_FIXTURE fan: poke=0x40C00174:0x0000002F poke=0x40C00178:0x008E0000 poke=0x40C0017C:0x00000030 poke=0x40C00180:0x008E0000
// PON_FIXTURE fan: poke=0x40C00184:0x00000031 poke=0x40C00188:0x008E0000 poke=0x40C0018C:0x00000032 poke=0x40C00190:0x008E0000
// PON_FIXTURE fan: poke=0x40C00194:0x00000033 poke=0x40C00198:0x008E0000 poke=0x40C0019C:0x00000034 poke=0x40C001A0:0x008E0000
// PON_FIXTURE fan: poke=0x40C001A4:0x00000035 poke=0x40C001A8:0x008E0000 poke=0x40C001AC:0x00000036 poke=0x40C001B0:0x008E0000
// PON_FIXTURE fan: poke=0x40C001B4:0x00000037 poke=0x40C001B8:0x008E0000 poke=0x40C001BC:0x00000038 poke=0x40C001C0:0x008E0000
// PON_FIXTURE fan: poke=0x40C001C4:0x00000039 poke=0x40C001C8:0x008E0000 poke=0x40C001CC:0x0000003A poke=0x40C001D0:0x008E0000
// PON_FIXTURE fan: poke=0x40C001D4:0x0000003B poke=0x40C001D8:0x008E0000 poke=0x40C001DC:0x0000003C poke=0x40C001E0:0x008E0000
// PON_FIXTURE fan: poke=0x40C001E4:0x0000003D poke=0x40C001E8:0x008E0000 poke=0x40C001EC:0x0000003E poke=0x40C001F0:0x008E0000
// PON_FIXTURE fan: poke=0x40C001F4:0x0000003F poke=0x40C001F8:0x008E0000 poke=0x40C001FC:0x00000040 poke=0x40C00200:0x008E0000
// PON_FIXTURE fan: poke=0x40C00204:0x00000041 poke=0x40C00208:0x008E0000 poke=0x40C0020C:0x00000042 poke=0x40C00210:0x008E0000
// PON_FIXTURE fan: poke=0x40C00214:0x00000043 poke=0x40C00218:0x008E0000 poke=0x40C0021C:0x00000044 poke=0x40C00220:0x008E0000
// PON_FIXTURE fan: poke=0x40C00224:0x00000045 poke=0x40C00228:0x008E0000 poke=0x40C0022C:0x00000046 poke=0x40C00230:0x008E0000
// PON_FIXTURE fan: poke=0x40C00234:0x00000047 poke=0x40C00238:0x008E0000 poke=0x40C0023C:0x00000048 poke=0x40C00240:0x008E0000
// PON_FIXTURE fan: poke=0x40C00244:0x00000049 poke=0x40C00248:0x008E0000 poke=0x40C0024C:0x0000004A poke=0x40C00250:0x008E0000
// PON_FIXTURE fan: poke=0x40C00254:0x0000004B poke=0x40C00258:0x008E0000 poke=0x40C0025C:0x0000004C poke=0x40C00260:0x008E0000
// PON_FIXTURE fan: poke=0x40C00264:0x0000004D poke=0x40C00268:0x008E0000 poke=0x40C0026C:0x0000004E poke=0x40C00270:0x008E0000
// PON_FIXTURE fan: poke=0x40C00274:0x0000004F poke=0x40C00278:0x008E0000 poke=0x40C0027C:0x00000050 poke=0x40C00280:0x008E0000
// PON_FIXTURE fan: poke=0x40C00284:0x00000051 poke=0x40C00288:0x008E0000 poke=0x40C0028C:0x00000052 poke=0x40C00290:0x008E0000
// PON_FIXTURE fan: poke=0x40C00294:0x00000053 poke=0x40C00298:0x008E0000 poke=0x40C0029C:0x00000054 poke=0x40C002A0:0x008E0000
// PON_FIXTURE fan: poke=0x40C002A4:0x00000055 poke=0x40C002A8:0x008E0000 poke=0x40C002AC:0x00000056 poke=0x40C002B0:0x008E0000
// PON_FIXTURE fan: poke=0x40C002B4:0x00000057 poke=0x40C002B8:0x008E0000 poke=0x40C002BC:0x00000058 poke=0x40C002C0:0x008E0000
// PON_FIXTURE fan: poke=0x40C002C4:0x00000059 poke=0x40C002C8:0x008E0000 poke=0x40C002CC:0x0000005A poke=0x40C002D0:0x008E0000
// PON_FIXTURE fan: poke=0x40C002D4:0x0000005B poke=0x40C002D8:0x008E0000 poke=0x40C002DC:0x0000005C poke=0x40C002E0:0x008E0000
// PON_FIXTURE fan: poke=0x40C002E4:0x0000005D poke=0x40C002E8:0x008E0000 poke=0x40C002EC:0x0000005E poke=0x40C002F0:0x008E0000
// PON_FIXTURE fan: poke=0x40C002F4:0x0000005F poke=0x40C002F8:0x008E0000 poke=0x40C002FC:0x00000060 poke=0x40C00300:0x008E0000
// PON_FIXTURE fan: poke=0x40C00304:0x00000061 poke=0x40C00308:0x008E0000 poke=0x40C0030C:0x00000062 poke=0x40C00310:0x008E0000
// PON_FIXTURE fan: poke=0x40C00314:0x00000063 poke=0x40C00318:0x008E0000 poke=0x40C0031C:0x00000064 poke=0x40C00320:0x008E0000
// PON_FIXTURE fan: poke=0x40C00324:0x00000065 poke=0x40C00328:0x008E0000 poke=0x40C0032C:0x00000066 poke=0x40C00330:0x008E0000
// PON_FIXTURE fan: poke=0x40C00334:0x00000067 poke=0x40C00338:0x008E0000 poke=0x40C0033C:0x00000068 poke=0x40C00340:0x008E0000
// PON_FIXTURE fan: poke=0x40C00344:0x00000069 poke=0x40C00348:0x008E0000 poke=0x40C0034C:0x0000006A poke=0x40C00350:0x008E0000
// PON_FIXTURE fan: poke=0x40C00354:0x0000006B poke=0x40C00358:0x008E0000 poke=0x40C0035C:0x0000006C poke=0x40C00360:0x008E0000
// PON_FIXTURE fan: poke=0x40C00364:0x0000006D poke=0x40C00368:0x008E0000 poke=0x40C0036C:0x0000006E poke=0x40C00370:0x008E0000
// PON_FIXTURE fan: poke=0x40C00374:0x0000006F poke=0x40C00378:0x008E0000 poke=0x40C0037C:0x00000070 poke=0x40C00380:0x008E0000
// PON_FIXTURE fan: poke=0x40C00384:0x00000071 poke=0x40C00388:0x008E0000 poke=0x40C0038C:0x00000072 poke=0x40C00390:0x008E0000
// PON_FIXTURE fan: poke=0x40C00394:0x00000073 poke=0x40C00398:0x008E0000 poke=0x40C0039C:0x00000074 poke=0x40C003A0:0x008E0000
// PON_FIXTURE fan: poke=0x40C003A4:0x00000075 poke=0x40C003A8:0x008E0000 poke=0x40C003AC:0x00000076 poke=0x40C003B0:0x008E0000
// PON_FIXTURE fan: poke=0x40C003B4:0x00000077 poke=0x40C003B8:0x008E0000 poke=0x40C003BC:0x00000078 poke=0x40C003C0:0x008E0000
// PON_FIXTURE fan: poke=0x40C003C4:0x00000079 poke=0x40C003C8:0x008E0000 poke=0x40C003CC:0x0000007A poke=0x40C003D0:0x008E0000
// PON_FIXTURE fan: poke=0x40C003D4:0x0000007B poke=0x40C003D8:0x008E0000 poke=0x40C003DC:0x0000007C poke=0x40C003E0:0x008E0000
// PON_FIXTURE fan: poke=0x40C003E4:0x0000007D poke=0x40C003E8:0x008E0000 poke=0x40C003EC:0x0000007E poke=0x40C003F0:0x008E0000
// PON_FIXTURE fan: poke=0x40C003F4:0x0000007F poke=0x40C003F8:0x008E0000 poke=0x40C003FC:0x00000080 poke=0x40C00400:0x008E0000
// PON_FIXTURE fan: poke=0x40C00404:0x00000081 poke=0x40C00408:0x008E0000 poke=0x40C0040C:0x00000082 poke=0x40C00410:0x008E0000
// PON_FIXTURE fan: poke=0x40C00414:0x00000083 poke=0x40C00418:0x008E0000 poke=0x40C0041C:0x00000084 poke=0x40C00420:0x008E0000
// PON_FIXTURE fan: poke=0x40C00424:0x00000085 poke=0x40C00428:0x008E0000 poke=0x40C0042C:0x00000086 poke=0x40C00430:0x008E0000
// PON_FIXTURE fan: poke=0x40C00434:0x00000087 poke=0x40C00438:0x008E0000 poke=0x40C0043C:0x00000088 poke=0x40C00440:0x008E0000
// PON_FIXTURE fan: poke=0x40C00444:0x00000089 poke=0x40C00448:0x008E0000 poke=0x40C0044C:0x0000008A poke=0x40C00450:0x008E0000
// PON_FIXTURE fan: poke=0x40C00454:0x0000008B poke=0x40C00458:0x008E0000 poke=0x40C0045C:0x0000008C poke=0x40C00460:0x008E0000
// PON_FIXTURE fan: poke=0x40C00464:0x0000008D poke=0x40C00468:0x008E0000 poke=0x40C0046C:0x0000000C poke=0x40C00470:0x000C0001
// PON_FIXTURE fan: poke=0x40C00474:0x0000008E

// ---- inline vector code (the library's hkVector4 methods) ------------------------------------
#define HKG_SHUF(v, a, b, c, d) __builtin_shufflevector((v), (v), a, b, c, d)
// a x b (a.yzx * b.zxy - a.zxy * b.yzx, w lane included).
static inline hkQuadReal hkGeom_cross(hkQuadReal a, hkQuadReal b) {
    return HKG_SHUF(a, 1, 2, 0, 3) * HKG_SHUF(b, 2, 0, 1, 3) - HKG_SHUF(a, 2, 0, 1, 3) * HKG_SHUF(b, 1, 2, 0, 3);
}
// dot3: z + (y + x) of a * b.
static inline f32 hkGeom_dot3(hkQuadReal a, hkQuadReal b) {
    hkQuadReal m = a * b;
    return m[2] + (m[1] + m[0]);
}
// 1 / sqrt(x): rsqrtss and one Newton step.
static inline f32 hkGeom_invSqrt(f32 x) {
    f32 r = __builtin_ia32_rsqrtss((hkQuadReal){x, 0.0f, 0.0f, 0.0f})[0];
    return (0.5f * r) * (3.0f - (x * r) * r);
}
// hkVector4::normalize3 (all four lanes scaled).
static inline hkQuadReal hkGeom_normalize3(hkQuadReal v) {
    return hkQuadSplat(hkGeom_invSqrt(hkGeom_dot3(v, v))) * v;
}
// a - b and a + b lane by lane on the x87 stack (fld, fsub / fadd, fstp).
static inline hkQuadReal hkGeom_subX87(hkQuadReal a, hkQuadReal b) {
    return (hkQuadReal){(f32)((x87)a[0] - (x87)b[0]), (f32)((x87)a[1] - (x87)b[1]), (f32)((x87)a[2] - (x87)b[2]),
                        (f32)((x87)a[3] - (x87)b[3])};
}
static inline hkQuadReal hkGeom_addX87(hkQuadReal a, hkQuadReal b) {
    return (hkQuadReal){(f32)((x87)a[0] + (x87)b[0]), (f32)((x87)a[1] + (x87)b[1]), (f32)((x87)a[2] + (x87)b[2]),
                        (f32)((x87)a[3] + (x87)b[3])};
}

// ---- local arrays of u16 (hkLocalArray<hkUint16>, out of line) ---------------------------------
// PON_FIXTURE stack: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C poke=0x4E000008:0x4D000000
// PON_FIXTURE stack: poke=0x4E00000C:{0|0x10|0x40|0x400} poke=0x4E000014:{0|0x4D000000|0xFFFFFFFF}

// PON_TEST: conv=thiscall args={0|1|7|8|0x30} ret=ptr use=stack
template <> PON_FUNC(0x001BA680) hkLocalArray<u16>::hkLocalArray(int n) {
    hkLocalArray_construct(this, n, (n * 2 + 15) & ~15);
}

// PON_FIXTURE local: poke=0x4F00010C:{0x4D000000|0x4D000100} poke=0x4F000110:{0|1|7|8} poke=0x4F000108:{0x80000008|8|0}

// PON_TEST: conv=thiscall ret=void use=stack use=local
template <> PON_FUNC(0x001BA710) hkLocalArray<u16>::~hkLocalArray() {
    hkLocalArray_destruct(this, (m_initialCapacity * 2 + 15) & ~15);
}

// ---- the merged hull's edges --------------------------------------------------------------------
// Copies the edges of src marked kept (m_info 1 or 2) to the end of dst, map[i]
// the new index of src edge i (0xFFFF: dropped), and renumbers the copies'
// twin and next indices through the map. The flag is not read.
// The triangle with marks; dst empty or holding two edges, its capacity full
// after zero to two copies (reserveMore); the map grown or not.
// PON_TEST: args=0x40000100,{0|1},0x40200100,0x40300100 ret=void use=ltri use=mem seeds=96
// PON_TEST: poke=0x40000108:{6|6|6|3|0} poke=0x40200104:0x40200110 poke=0x40200108:{0|2|1}
// PON_TEST: poke=0x4020010C:{0x80000080|0x80000002|0x80000003|6} poke=0x40300100:0x40400000 poke=0x40300104:0
// PON_TEST: poke=0x40300108:{0x80000000|8|0x80000004|3} poke=0x40200118:0x00050007 poke=0x4020011C:0x00010000
// PON_TEST: poke=0x40200120:0x00030006 poke=0x40200124:0x00020000
PON_FUNC(0x001BA550) void hkGeom_copyKeptEdges_001BA550(const hkGeomHull* src, hkBool isLeft, hkGeomHull* dst,
                                                        hkArray<u16>* map) {
    hkArray_setSize(*map, src->m_edges.m_size);
    int first = dst->m_edges.m_size;
    for (int i = 0; i < src->m_edges.m_size; i++) {
        const hkGeomEdge* e = &src->m_edges.m_data[i];
        if (e->m_info == 1 || e->m_info == 2) {
            map->m_data[i] = (u16)dst->m_edges.m_size;
            if (dst->m_edges.m_size == (dst->m_edges.m_capacityAndFlags & 0x7FFFFFFF))
                hkArrayUtil::reserveMore(&dst->m_edges, sizeof(hkGeomEdge));
            dst->m_edges.m_data[dst->m_edges.m_size] = *e;
            dst->m_edges.m_size++;
        } else {
            map->m_data[i] = 0xFFFF;
        }
    }
    for (int j = first; j < dst->m_edges.m_size; j++) {
        hkGeomEdge* e = &dst->m_edges.m_data[j];
        e->m_twin = map->m_data[e->m_twin];
        e->m_next = map->m_data[e->m_next];
    }
}

// The merged hull: the kept edges of both hulls, then three edges per band
// edge (taken last to first): two new ones along the band and the band edge's
// partner (an existing seam edge marked 2, else a new one), linked in a ring.
// The prism's band (0x40200100: five entries, steps on either hull, seam edges
// shared or not, one right edge dropped) or a band whose left edges are all
// dropped (0x40200200: every step on the right); the merged hull at 0x40400100
// (its in-place capacity enough or reserved).
// PON_TEST: args=0x40000100,0x40100100,{0x40200100|0x40200100|0x40200200},0x40400100 ret=void use=prism use=stackmem
// PON_TEST: execute=0x001BA680 execute=0x001BA710 execute=0x001BA550 seeds=96
// PON_TEST: poke=0x40400100:0x4D000000 poke=0x40400104:0x40400110 poke=0x40400108:{0|7} poke=0x4040010C:{0x80000080|0x80000080|0x80000010}
// PON_TEST: poke=0x40200100:0x40300000 poke=0x40200104:5 poke=0x40200108:0x80000080
// PON_TEST: poke=0x40300000:0x40000110 poke=0x40300004:0x40100118 poke=0x40300010:0x40000110 poke=0x40300014:0x40100128
// PON_TEST: poke=0x40300020:0x40000120 poke=0x40300024:0x40100120 poke=0x40300030:0x40000130 poke=0x40300034:0x40100138
// PON_TEST: poke=0x40300040:0x40000130 poke=0x40300044:0x40100128
// PON_TEST: poke=0x40200200:0x40300100 poke=0x40200204:3 poke=0x40200208:3
// PON_TEST: poke=0x40300100:0x40000138 poke=0x40300104:0x40100118 poke=0x40300110:0x40000138 poke=0x40300114:0x40100138
// PON_TEST: poke=0x40300120:0x40000138 poke=0x40300124:0x40100118
PON_FUNC(0x001BAA60) void hkGeom_stitchHulls_001BAA60(const hkGeomHull* left, const hkGeomHull* right,
                                                      hkArray<hkGeomBridge>* bridges, hkGeomHull* out) {
    out->m_edges.m_size = 0;
    hkLocalArray<u16> mapLeft(left->m_edges.m_size);
    hkGeom_copyKeptEdges_001BA550(left, hkBool(true), out, &mapLeft);
    hkLocalArray<u16> mapRight(right->m_edges.m_size);
    hkGeom_copyKeptEdges_001BA550(right, hkBool(false), out, &mapRight);
    hkArray_reserveExactly(out->m_edges, out->m_edges.m_size + bridges->m_size * 3);
    for (int i = 0; i < bridges->m_size; i++) {
        hkGeomBridge* b = &bridges->m_data[i];
        hkGeomEdge* ea = b->m_edgeA;
        b->m_vertexA = ea->m_vertex;
        b->m_vertexANext = left->m_edges.m_data[ea->m_next].m_vertex;
        hkGeomEdge* eb = b->m_edgeB;
        b->m_vertexB = eb->m_vertex;
        int twinB = (int)(&right->m_edges.m_data[eb->m_twin] - right->m_edges.m_data);
        u32 v = mapLeft.m_data[ea - left->m_edges.m_data];
        b->m_edgeA = v == 0xFFFF ? 0 : &out->m_edges.m_data[v];
        v = mapRight.m_data[twinB];
        b->m_edgeB = v == 0xFFFF ? 0 : &out->m_edges.m_data[v];
    }
    int n = bridges->m_size;
    hkGeomEdge* outData = out->m_edges.m_data;
    hkGeomEdge* prev = 0;
    int firstNew = out->m_edges.m_size;
    int prevIndex = 0xFFFF;
    hkGeomBridge* prevBridge = bridges->m_data;
    for (int i = n - 1; i >= 0; i--) {
        hkGeomBridge* b = &bridges->m_data[i];
        int i1 = out->m_edges.m_size;
        hkGeomEdge* e1 = &out->m_edges.m_data[out->m_edges.m_size++];
        int i2 = out->m_edges.m_size;
        hkGeomEdge* e2 = &out->m_edges.m_data[out->m_edges.m_size++];
        u16 v2;
        u16 next2;
        if (b->m_edgeA == prevBridge->m_edgeA) {
            hkGeomEdge* eb = b->m_edgeB;
            u8 shared = eb->m_info == 2;
            int t = shared ? eb->m_twin : out->m_edges.m_size;
            hkGeomEdge* e3 = shared ? &outData[eb->m_twin] : &out->m_edges.m_data[out->m_edges.m_size++];
            e1->m_vertex = b->m_edgeB->m_vertex;
            e1->m_next = (u16)i2;
            e1->m_twin = (u16)prevIndex;
            if (prev != 0)
                prev->m_twin = (u16)i1;
            e3->m_vertex = b->m_vertexB;
            e3->m_next = (u16)i1;
            e3->m_twin = (u16)(b->m_edgeB - outData);
            b->m_edgeB->m_twin = (u16)t;
            v2 = b->m_vertexA;
            next2 = (u16)t;
        } else {
            hkGeomEdge* ea = b->m_edgeA;
            u8 shared = ea->m_info == 2;
            int t = shared ? ea->m_twin : out->m_edges.m_size;
            hkGeomEdge* e3 = shared ? &outData[ea->m_twin] : &out->m_edges.m_data[out->m_edges.m_size++];
            e1->m_vertex = b->m_vertexB;
            e1->m_next = (u16)t;
            e1->m_twin = (u16)prevIndex;
            if (prev != 0)
                prev->m_twin = (u16)i1;
            e3->m_vertex = b->m_vertexANext;
            e3->m_next = (u16)i2;
            e3->m_twin = (u16)(b->m_edgeA - outData);
            b->m_edgeA->m_twin = (u16)t;
            v2 = b->m_edgeA->m_vertex;
            next2 = (u16)i1;
        }
        e2->m_vertex = v2;
        e2->m_next = next2;
        prevIndex = i2;
        prevBridge = b;
        prev = e2;
    }
    prev->m_twin = (u16)firstNew;
    outData[firstNew].m_twin = (u16)prevIndex;
}

// ---- merging hulls of one or two points ---------------------------------------------------------
// Both hulls points or segments: the points (lowest index first) as A, B, C (and
// D for two segments). When B - A and C - B (and D - B) have the same direction
// (|unit difference|^2 below the tolerance), out becomes the longest of the
// segments AB, BC, CA (C replaced by D when D is farther from B): true. Point and
// point give the segment: true. Otherwise (a hull of 3+ edges, or a real
// triangle) false.
// Hull pairs (left: segments 0-1, 15-1 (swapped), 20-21, 23-24, 0-2, 0-10, the
// point 15, three edges; right: segments 10-14, 14-10 (swapped), 13-2, 11-0
// (duplicate points), 10-13, the points 22, 25, 10, 20, 15, three edges) over the x
// axis points 0, 1, 1.5, 2, 3 and 20 (-1, 0, 0), 21 (1, 0, 0), 22 (1 + 2^-23,
// 0, 0), 23 (1 - 2^-24, 0, 0), 24 (1, 0, 0), 25 (3, 0, 0): collinear pairs with D
// farther from B than C, C beyond B by one ulp (|AC|^2 rounds to |AB|^2: AB
// is the longest) or A one ulp before B (|AC|^2 rounds to |BC|^2: BC), segments
// off the line, points; tolerance the builder's 4e-6, 0.5, 0, or 5 (every
// direction passes: with the segment 0-2 and the point 1.5 AB is the longest,
// with 0-1 and the point -1 BC).
// PON_TEST: args=0x40F00000,{0x368637BD|0x368637BD|0x3F000000|0|0x40A00000|0x40A00000},{0x40000100|0x40000100|0x40000200|0x40000300|0x40000400|0x40000500|0x40000600|0x40000700|0x40000800|0x40000800},{0x40100100|0x40100200|0x40100300|0x40100400|0x40100500|0x40100600|0x40100700|0x40100800|0x40100900|0x40100A00|0x40100A00|0x40100B00|0x40100B00},0x40200100
// PON_TEST: ret=ptr use=points seeds=1024 execute=0x001B7640
// PON_TEST: poke=0x40000800:0x4D000000 poke=0x40000804:0x40000810 poke=0x40000808:2 poke=0x4000080C:0x80000080
// PON_TEST: poke=0x40000810:0x00010000 poke=0x40000814:1 poke=0x40000818:0x0000000A poke=0x4000081C:0
// PON_TEST: poke=0x40100A00:0x4D000000 poke=0x40100A04:0x40100A10 poke=0x40100A08:1 poke=0x40100A0C:0x80000080
// PON_TEST: poke=0x40100A10:0x00000014 poke=0x40100A14:0
// PON_TEST: poke=0x40100B00:0x4D000000 poke=0x40100B04:0x40100B10 poke=0x40100B08:1 poke=0x40100B0C:0x80000080
// PON_TEST: poke=0x40100B10:0x0000000F poke=0x40100B14:0
// PON_TEST: poke=0x40000100:0x4D000000 poke=0x40000104:0x40000110 poke=0x40000108:2 poke=0x4000010C:0x80000080
// PON_TEST: poke=0x40000110:0x00010000 poke=0x40000114:1 poke=0x40000118:0x00000001 poke=0x4000011C:0
// PON_TEST: poke=0x40000200:0x4D000000 poke=0x40000204:0x40000210 poke=0x40000208:2 poke=0x4000020C:0x80000080
// PON_TEST: poke=0x40000210:0x0001000F poke=0x40000214:1 poke=0x40000218:0x00000001 poke=0x4000021C:0
// PON_TEST: poke=0x40000300:0x4D000000 poke=0x40000304:0x40000310 poke=0x40000308:1 poke=0x4000030C:0x80000080
// PON_TEST: poke=0x40000310:0x0000000F poke=0x40000314:0 poke=0x40000400:0x4D000000 poke=0x40000404:0x40000410
// PON_TEST: poke=0x40000408:3 poke=0x4000040C:0x80000080 poke=0x40000410:0x00000000 poke=0x40000414:0
// PON_TEST: poke=0x40000500:0x4D000000 poke=0x40000504:0x40000510 poke=0x40000508:2 poke=0x4000050C:0x80000080
// PON_TEST: poke=0x40000510:0x00010014 poke=0x40000514:1 poke=0x40000518:0x00000015 poke=0x4000051C:0
// PON_TEST: poke=0x40000600:0x4D000000 poke=0x40000604:0x40000610 poke=0x40000608:2 poke=0x4000060C:0x80000080
// PON_TEST: poke=0x40000610:0x00010017 poke=0x40000614:1 poke=0x40000618:0x00000018 poke=0x4000061C:0
// PON_TEST: poke=0x40000700:0x4D000000 poke=0x40000704:0x40000710 poke=0x40000708:2 poke=0x4000070C:0x80000080
// PON_TEST: poke=0x40000710:0x00010000 poke=0x40000714:1 poke=0x40000718:0x00000002 poke=0x4000071C:0
// PON_TEST: poke=0x40100100:0x4D000000 poke=0x40100104:0x40100110 poke=0x40100108:2 poke=0x4010010C:0x80000080
// PON_TEST: poke=0x40100110:0x0001000A poke=0x40100114:1 poke=0x40100118:0x0000000E poke=0x4010011C:0
// PON_TEST: poke=0x40100200:0x4D000000 poke=0x40100204:0x40100210 poke=0x40100208:2 poke=0x4010020C:0x80000080
// PON_TEST: poke=0x40100210:0x0001000E poke=0x40100214:1 poke=0x40100218:0x0000000A poke=0x4010021C:0
// PON_TEST: poke=0x40100300:0x4D000000 poke=0x40100304:0x40100310 poke=0x40100308:1 poke=0x4010030C:0x80000080
// PON_TEST: poke=0x40100310:0x00000016 poke=0x40100314:0 poke=0x40100400:0x4D000000 poke=0x40100404:0x40100410
// PON_TEST: poke=0x40100408:1 poke=0x4010040C:0x80000080 poke=0x40100410:0x00000019 poke=0x40100414:0
// PON_TEST: poke=0x40100500:0x4D000000 poke=0x40100504:0x40100510 poke=0x40100508:2 poke=0x4010050C:0x80000080
// PON_TEST: poke=0x40100510:0x0001000D poke=0x40100514:1 poke=0x40100518:0x00000002 poke=0x4010051C:0
// PON_TEST: poke=0x40100600:0x4D000000 poke=0x40100604:0x40100610 poke=0x40100608:3 poke=0x4010060C:0x80000080
// PON_TEST: poke=0x40100610:0x0000000A poke=0x40100614:0 poke=0x40100700:0x4D000000 poke=0x40100704:0x40100710
// PON_TEST: poke=0x40100708:1 poke=0x4010070C:0x80000080 poke=0x40100710:0x0000000A poke=0x40100714:0
// PON_TEST: poke=0x40100800:0x4D000000 poke=0x40100804:0x40100810 poke=0x40100808:2 poke=0x4010080C:0x80000080
// PON_TEST: poke=0x40100810:0x0001000B poke=0x40100814:1 poke=0x40100818:0x00000000 poke=0x4010081C:0
// PON_TEST: poke=0x40100900:0x4D000000 poke=0x40100904:0x40100910 poke=0x40100908:2 poke=0x4010090C:0x80000080
// PON_TEST: poke=0x40100910:0x0001000A poke=0x40100914:1 poke=0x40100918:0x0000000D poke=0x4010091C:0
// PON_TEST: poke=0x4D000140:0xBF800000 poke=0x4D000144:0 poke=0x4D000148:0 poke=0x4D00014C:0 poke=0x4D000150:0x3F800000
// PON_TEST: poke=0x4D000154:0 poke=0x4D000158:0 poke=0x4D00015C:0 poke=0x4D000160:0x3F800001 poke=0x4D000164:0
// PON_TEST: poke=0x4D000168:0 poke=0x4D00016C:0 poke=0x4D000170:0x3F7FFFFF poke=0x4D000174:0 poke=0x4D000178:0
// PON_TEST: poke=0x4D00017C:0 poke=0x4D000180:0x3F800000 poke=0x4D000184:0 poke=0x4D000188:0 poke=0x4D00018C:0
// PON_TEST: poke=0x4D000190:0x40400000 poke=0x4D000194:0 poke=0x4D000198:0 poke=0x4D00019C:0
PON_FUNC(0x001B7E90) hkBool* hkGeom_mergeDegenerateHulls_001B7E90(hkBool* result, f32 tolerance,
                                                                  const hkGeomHull* left, const hkGeomHull* right,
                                                                  hkGeomHull* out) {
    hkVector4* base = left->m_vertexBase;
    if (left->m_edges.m_size >= 3 || right->m_edges.m_size >= 3) {
        result->m_bool = 0;
        return result;
    }
    int d = 0;
    int count = 3;
    int a, b, c;
    if (left->m_edges.m_size == 2) {
        const hkGeomEdge* e = left->m_edges.m_data;
        a = e[0].m_vertex;
        b = e[e[0].m_twin].m_vertex;
        if (b < a) {
            int t = a;
            a = b;
            b = t;
        }
        c = right->m_edges.m_data[0].m_vertex;
        if (right->m_edges.m_size == 2) {
            const hkGeomEdge* f = right->m_edges.m_data;
            d = f[f[0].m_twin].m_vertex;
            if (d < c) {
                int t = c;
                c = d;
                d = t;
            }
            count = 4;
        }
    } else {
        if (right->m_edges.m_size != 2) {
            out->setSegment(left->m_edges.m_data[0].m_vertex, right->m_edges.m_data[0].m_vertex);
            result->m_bool = 1;
            return result;
        }
        const hkGeomEdge* f = right->m_edges.m_data;
        a = left->m_edges.m_data[0].m_vertex;
        b = f[f[0].m_twin].m_vertex;
        c = f[0].m_vertex;
        if (b < a) {
            int t = a;
            a = b;
            b = t;
        }
    }
    const hkVector4* pA = &base[a];
    const hkVector4* pB = &base[b];
    hkQuadReal d1 = hkGeom_subX87(pB->m_quad, pA->m_quad);
    f32 l1 = hkGeom_dot3(d1, d1);
    const hkVector4* pC = &base[c];
    hkQuadReal d2 = hkGeom_subX87(pC->m_quad, pB->m_quad);
    f32 l2 = hkGeom_dot3(d2, d2);
    hkQuadReal d3 = hkGeom_subX87(pA->m_quad, pC->m_quad);
    f32 l3 = hkGeom_dot3(d3, d3);
    hkQuadReal u1 = hkGeom_normalize3(d1);
    hkQuadReal u2 = hkGeom_normalize3(d2);
    hkQuadReal w = hkGeom_subX87(u2, u1);
    if (!(hkGeom_dot3(w, w) < tolerance)) {
        result->m_bool = 0;
        return result;
    }
    if (count == 4) {
        const hkVector4* pD = &base[d];
        hkQuadReal d4 = hkGeom_subX87(pD->m_quad, pB->m_quad);
        f32 l4 = hkGeom_dot3(d4, d4);
        hkQuadReal u4 = hkGeom_normalize3(d4);
        hkQuadReal w2 = hkGeom_subX87(u2, u4);
        if (!(hkGeom_dot3(w2, w2) < tolerance)) {
            result->m_bool = 0;
            return result;
        }
        if (l4 > l2) {
            c = d;
            hkVector4 t;
            hkGeom_sub4_001B7640(&t, pD, pA);
            l3 = hkGeom_dot3(t.m_quad, t.m_quad);
        }
    }
    f32 m = l2 > l3 ? l2 : l3;
    if (l1 > m)
        m = l1;
    if (l1 == m)
        out->setSegment(a, b);
    else if (l2 == m)
        out->setSegment(b, c);
    else if (l3 == m)
        out->setSegment(c, a);
    result->m_bool = 1;
    return result;
}

// ---- the bridge ---------------------------------------------------------------------------------
// The unit normal of the plane through a and b that contains the y axis
// direction (z when a - b is along y); (0, -1, 0) when a and b share x and y.
// Pairs of the points: same x and y (0 / 4, 0 / 11), along y (0 / 2), general.
// PON_TEST: args={0x4D000000|0x4D000030|0x4D0000C0|0x4D0000D0|0x4D000080},{0x4D000040|0x4D000020|0x4D0000B0|0x4D000000|0x4D000070},0x40200100
// PON_TEST: ret=void use=points seeds=96
PON_FUNC(0x001B8430) void hkGeom_edgeSideNormal_001B8430(const hkVector4* a, const hkVector4* b, hkVector4* out) {
    if (a->m_quad[0] == b->m_quad[0] && a->m_quad[1] == b->m_quad[1]) {
        out->m_quad = (hkQuadReal){0.0f, -1.0f, 0.0f, 0.0f};
        return;
    }
    hkQuadReal n = hkGeom_normalize3(hkGeom_subX87(a->m_quad, b->m_quad));
    hkQuadReal c = hkGeom_cross(n, (hkQuadReal){0.0f, 1.0f, 0.0f, 0.0f});
    out->m_quad = c;
    if (hkGeom_dot3(c, c) < 1.1920928955078125e-07f)
        out->m_quad = hkGeom_cross(n, (hkQuadReal){0.0f, 0.0f, 1.0f, 0.0f});
    out->m_quad = hkGeom_normalize3(out->m_quad);
}

// The starting edge of the wrap: from the first edges' vertices, moves either
// end to a point of its hull in front of the plane through the edge (more than
// 1e-8) until no point is (at most 2 x (edges of both) rounds). The candidate
// (no parent, vertex -1) and the plane's normal are written.
// The prism's triangles with some right vertices moved (apex 8, 12, 13, the
// cube corners) and a left vertex 16 = (0.5, -5e-9, 0.5) (5e-9 in front of the
// plane y = 0: not enough to move), fewer edges on either side (none: no rounds).
// PON_TEST: args=0x40000100,0x40100100,0x40200100,0x40300100 ret=void use=prism use=points seeds=96
// PON_TEST: execute=0x001B8430 poke=0x40000108:{6|6|6|2|0} poke=0x40100108:{6|6|4|1|0}
// PON_TEST: poke=0x40100110:{0x00010004|0x00010008|0x0001000C|0x00010006} poke=0x40100120:{0x00030005|0x0003000D|0x00030002}
// PON_TEST: poke=0x40000120:{0x00030001|0x0003000C|0x00030010} poke=0x4D000100:0x3F000000 poke=0x4D000104:0xB1ABCC77
// PON_TEST: poke=0x4D000108:0x3F000000 poke=0x4D00010C:0
PON_FUNC(0x001B8640) void hkGeom_findBridge_001B8640(const hkGeomHull* left, const hkGeomHull* right,
                                                     hkGeomWrapCandidate* bridge, hkVector4* plane) {
    hkVector4* base = left->m_vertexBase;
    bridge->m_edgeA = left->m_edges.m_data;
    bridge->m_edgeB = right->m_edges.m_data;
    bridge->m_parent = 0;
    bridge->m_key = 0.0f;
    bridge->m_vertex = 0xFFFFFFFF;
    const hkVector4* pb = &base[bridge->m_edgeB->m_vertex];
    const hkVector4* pa = &base[bridge->m_edgeA->m_vertex];
    hkGeom_edgeSideNormal_001B8430(pa, pb, plane);
    int rounds = (left->m_edges.m_size + right->m_edges.m_size) * 2;
    for (int r = 0; r < rounds; r++) {
        u8 moved = 0;
        for (int i = left->m_edges.m_size - 1; i >= 0; i--) {
            hkGeomEdge* e = &left->m_edges.m_data[i];
            const hkVector4* p = &base[e->m_vertex];
            if (hkGeom_dot3(plane->m_quad, hkGeom_subX87(p->m_quad, pa->m_quad)) > 1e-8f) {
                bridge->m_edgeA = e;
                pa = p;
                hkGeom_edgeSideNormal_001B8430(p, pb, plane);
                moved = 1;
            }
        }
        for (int i = right->m_edges.m_size - 1; i >= 0; i--) {
            hkGeomEdge* e = &right->m_edges.m_data[i];
            const hkVector4* p = &base[e->m_vertex];
            if (hkGeom_dot3(plane->m_quad, hkGeom_subX87(p->m_quad, pb->m_quad)) > 1e-8f) {
                bridge->m_edgeB = e;
                pb = p;
                hkGeom_edgeSideNormal_001B8430(pa, p, plane);
                moved = 1;
            }
        }
        if (!moved)
            return;
        hkGeom_edgeSideNormal_001B8430(pa, pb, plane);
    }
}

// ---- the wrap ------------------------------------------------------------------------------------
// The angle (0..8, a pseudo-angle: the quadrant number times two plus a
// tangent) of the plane through the edge a - b and the point p, around that
// edge from the plane with normal dir; 1.7e38 when p is on the edge (the
// squared sine and cosine below m_08). Returned unrounded in ST0.
// The probes around the x axis edge (or the edge 0 - 2, parallel to the
// direction: NaN sine), tolerances m_08 / m_30 the builder's or zero.
// PON_TEST: args=0x40000100,{0x40500000|0x40500010|0x40500020|0x40500030|0x40500040|0x40500050|0x40500060|0x40500070|0x40500080|0x40500090|0x405000A0|0x405000B0|0x405000C0|0x405000D0|0x405000E0},{0x40600000|0x40600000|0x40600010},0x4D000000,{0x4D000010|0x4D000010|0x4D000010|0x4D000010|0x4D000020}
// PON_TEST: ret=double use=points use=probes use=dirs seeds=256
// PON_TEST: poke=0x40000108:{0x368637BD|0|0} poke=0x40000130:{0x37A7C5AC|0|0x37A7C5AC}
PON_FUNC(0x001B8860) x87 hkGeom_wrapAngle_001B8860(const hkGeomConvexHullTolerances* tol, const hkVector4* p,
                                                    const hkVector4* dir, const hkVector4* a, const hkVector4* b) {
    hkQuadReal d = hkGeom_subX87(p->m_quad, a->m_quad);
    hkQuadReal n = hkQuadSplat(hkGeom_invSqrt(hkGeom_dot3(d, d))) * d;
    hkQuadReal dq = dir->m_quad;
    f32 cosA = hkGeom_dot3(dq, n);
    f32 x = -cosA;
    hkQuadReal e = hkGeom_subX87(a->m_quad, b->m_quad);
    hkQuadReal c = hkGeom_cross(e, dq);
    f32 s = hkGeom_invSqrt(hkGeom_dot3(c, c));
    f32 y = hkGeom_dot3(hkQuadSplat(s) * c, n);
    if ((x87)y * (x87)y + (x87)x * (x87)x < (x87)tol->m_08)
        return (x87)0x1.fffffep+126f;
    f32 tolA = tol->m_30;
    f32 ax = __builtin_fabsf(x);
    x87 r;
    if (ax < 1e-6f && __builtin_fabsf(y) < 1e-7f) {
        r = y < 0.0f ? (x87)4.0f : (x87)0.0f;
    } else if (__builtin_fabsf(y) < ax) {
        r = (x87)2.0f - (x87)y / (x87)x;
        r = r + (x < -1e-6f ? (x87)4.0f : (x87)0.0f);
    } else {
        x87 q = (x87)x / (x87)y;
        if (y < -0.999999f && ax < 1e-6f)
            r = (x87)4.0f;
        else
            r = q + (y < -1e-6f ? (x87)4.0f : (x87)0.0f);
        if (__builtin_fabsl(r) < (x87)tolA)
            r = (x87)0.0f;
        else
            r = r + ((y > 1e-6f && ax < 1e-7f) ? (x87)8.0f : (x87)0.0f);
    }
    if (r < -(x87)tolA)
        r = r + (x87)8.0f;
    if (r > (x87)8.0f)
        r = (x87)0.0f;
    return r;
}

// The next candidates of a wrap candidate: the edges of both angle lists
// (sorted) within *tolerance of the smallest angle, each a triangle of the
// candidate's edge and that edge's vertex, keyed by the summed angle. A
// candidate already in the list for the same vertices keeps the larger key.
// The candidate (prism edges e0 / f0, key 0.25) with angle lists of the prism's
// edges (sorted; either empty), the tolerance tiny, 0.5 or 0; the output empty
// or holding two candidates that match a new one (key smaller, equal or larger), its
// capacity full (reserveMore) or not.
// PON_TEST: args=0x40700100,0x40200100,0x40300100,0x40400100,0x40500100 ret=void use=prism use=mem seeds=128
// PON_TEST: poke=0x40700100:{0x322BCC77|0x3F000000|0x3F000000|0}
// PON_TEST: poke=0x40200100:0x40000110 poke=0x40200104:0x40100110 poke=0x40200108:0x40200200 poke=0x4020010C:7
// PON_TEST: poke=0x40200110:0x3E800000
// PON_TEST: poke=0x40300100:0x40300200 poke=0x40300104:{3|3|2|0} poke=0x40300108:0x80000010
// PON_TEST: poke=0x40300200:0x40000120 poke=0x40300204:0x3F000000 poke=0x40300208:0x40000130 poke=0x4030020C:0x3F000002
// PON_TEST: poke=0x40300210:0x40000118 poke=0x40300214:0x40000000
// PON_TEST: poke=0x40400100:0x40400200 poke=0x40400104:{3|3|1|0} poke=0x40400108:0x80000010
// PON_TEST: poke=0x40400200:0x40100120 poke=0x40400204:{0x3ECCCCCD|0x3F19999A} poke=0x40400208:0x40100130 poke=0x4040020C:0x3F666666
// PON_TEST: poke=0x40400210:0x40100138 poke=0x40400214:0x40400000
// PON_TEST: poke=0x40500100:0x40500200 poke=0x40500104:{0|2|2} poke=0x40500108:{0x80000010|0x80000002|0x80000003|2}
// PON_TEST: poke=0x40500200:0x40000120 poke=0x40500204:0x40100110 poke=0x40500208:0x40200300 poke=0x4050020C:0
// PON_TEST: poke=0x40500210:{0x3DCCCCCD|0x40A00000|0x3EB33333|0x3E800000} poke=0x40500214:0x40000110 poke=0x40500218:0x40100120
// PON_TEST: poke=0x4050021C:0x40200300 poke=0x40500220:4 poke=0x40500224:{0x3E4CCCCD|0x41100000|0x3E800000}
PON_FUNC(0x001B90B0) void hkGeom_addWrapCandidates_001B90B0(const f32* tolerance, hkGeomWrapCandidate* cand,
                                                            const hkArray<hkGeomEdgeAngle>* left,
                                                            const hkArray<hkGeomEdgeAngle>* right,
                                                            hkArray<hkGeomWrapCandidate>* out) {
    f32 minAngle;
    if (left->m_size == 0) {
        minAngle = right->m_data[0].m_angle;
    } else if (right->m_size == 0) {
        minAngle = left->m_data[0].m_angle;
    } else {
        f32 l = left->m_data[0].m_angle;
        f32 r = right->m_data[0].m_angle;
        minAngle = l < r ? l : r;
    }
    hkGeomEdge* edgeB = cand->m_edgeB;
    for (int i = 0; i < left->m_size; i++) {
        x87 diff = (x87)left->m_data[i].m_angle - (x87)minAngle;
        if (diff > (x87)*tolerance)
            break;
        hkGeomEdge* e = left->m_data[i].m_edge;
        f32 key = (f32)(diff + (x87)cand->m_key);
        u32 v = cand->m_edgeA->m_vertex;
        int j;
        for (j = 0; j < out->m_size; j++) {
            hkGeomWrapCandidate* c = &out->m_data[j];
            if (c->m_edgeA->m_vertex == e->m_vertex && c->m_edgeB->m_vertex == edgeB->m_vertex && c->m_vertex == v)
                break;
        }
        if (j < out->m_size) {
            hkGeomWrapCandidate* c = &out->m_data[j];
            if (c->m_key < key) {
                c->m_edgeA = e;
                c->m_edgeB = edgeB;
                c->m_parent = cand;
                c->m_vertex = v;
                c->m_key = key;
            }
            continue;
        }
        if (out->m_size == (out->m_capacityAndFlags & 0x7FFFFFFF))
            hkArrayUtil::reserveMore(out, sizeof(hkGeomWrapCandidate));
        hkGeomWrapCandidate* c = &out->m_data[out->m_size];
        c->m_edgeA = e;
        c->m_edgeB = edgeB;
        c->m_parent = cand;
        c->m_vertex = v;
        c->m_key = key;
        out->m_size++;
    }
    hkGeomEdge* edgeA = cand->m_edgeA;
    for (int i = 0; i < right->m_size; i++) {
        x87 diff = (x87)right->m_data[i].m_angle - (x87)minAngle;
        if (diff > (x87)*tolerance)
            break;
        u32 v = cand->m_edgeB->m_vertex;
        hkGeomEdge* e = right->m_data[i].m_edge;
        f32 key = (f32)(diff + (x87)cand->m_key);
        int j;
        for (j = 0; j < out->m_size; j++) {
            hkGeomWrapCandidate* c = &out->m_data[j];
            if (c->m_edgeA->m_vertex == edgeA->m_vertex && c->m_edgeB->m_vertex == e->m_vertex && c->m_vertex == v)
                break;
        }
        if (j < out->m_size) {
            hkGeomWrapCandidate* c = &out->m_data[j];
            if (c->m_key < key) {
                c->m_edgeA = edgeA;
                c->m_edgeB = e;
                c->m_parent = cand;
                c->m_vertex = v;
                c->m_key = key;
            }
            continue;
        }
        if (out->m_size == (out->m_capacityAndFlags & 0x7FFFFFFF))
            hkArrayUtil::reserveMore(out, sizeof(hkGeomWrapCandidate));
        hkGeomWrapCandidate* c = &out->m_data[out->m_size];
        c->m_edgeA = edgeA;
        c->m_edgeB = e;
        c->m_parent = cand;
        c->m_vertex = v;
        c->m_key = key;
        out->m_size++;
    }
}

// Angle ties: when the two smallest angles of the list are within m_0C, the
// edges within m_0C of the first are measured again around a turned axis (dir
// crossed with a - b, or the reverse near the angle 4) and the smallest one
// stays as the list's only entry (with the original first angle).
// Angle lists of the prism's left edges (0x40300100: first angle 0, 3.99,
// 7.999, 7.9 (8 - 0.1 rounds to it) or 2, the next ones close or not; or the 66 ties, which outgrow the
// local array: reserveMore runs with a new block, memCpy for real), the
// tolerance m_0C 1e-6, 0.1 or 0.5, the edge's vertex the wrap edge's a or not.
// PON_TEST: args=0x40700100,0x40000100,{0x40600000|0x40600010},{0x40000110|0x40000120},{0x4D000000|0x4D000030},{0x4D000010|0x4D000070},{0x40300100|0x40300100|0x40300200}
// PON_TEST: ret=void use=prism use=points use=dirs use=mem use=ties66 seeds=128
// PON_TEST: execute=0x001B8860 execute=0x001B7990 shallow=0x00184D90 execute=0x00185250 stub=0x00182EE0:0x40900000
// PON_TEST: deref=0x001B8860:2:16 deref=0x001B8860:3:16 deref=0x001B8860:4:16
// PON_TEST: poke=0x40700108:0x368637BD poke=0x4070010C:{0x358637BD|0x3DCCCCCD|0x3F000000} poke=0x40700130:0x37A7C5AC
// PON_TEST: poke=0x40300100:0x40400000 poke=0x40300104:{1|2|4|4} poke=0x40300108:{0x80000010|0}
// PON_TEST: poke=0x40400000:0x40000110 poke=0x40400004:{0|0x407F5C29|0x40FFF7CF|0x40000000|0x40FCCCCD}
// PON_TEST: poke=0x40400008:0x40000120 poke=0x4040000C:{0x3D4CCCCD|0x40800000|0x41000000|0x400570A4|0x3F800000}
// PON_TEST: poke=0x40400010:0x40000130 poke=0x40400014:{0x3DA3D70A|0x4080A3D7|0x400CCCCD}
// PON_TEST: poke=0x40400018:0x40000118 poke=0x4040001C:{0x3E99999A|0x40A00000|0x41000000}
PON_FUNC(0x001BAE10) void hkGeom_resolveAngleTies_001BAE10(const hkGeomConvexHullTolerances* tol,
                                                           const hkGeomHull* hull, const hkVector4* dir,
                                                           const hkGeomEdge* edge, const hkVector4* a,
                                                           const hkVector4* b, hkArray<hkGeomEdgeAngle>* list) {
    hkVector4* base = hull->m_vertexBase;
    f32 tolA = tol->m_0C;
    if (list->m_size <= 1)
        return;
    if (!((x87)list->m_data[1].m_angle - (x87)list->m_data[0].m_angle < (x87)tolA))
        return;
    hkInplaceArray<hkGeomEdgeAngle, 64> close;
    f32 first = list->m_data[0].m_angle;
    for (int i = 0; i < list->m_size; i++) {
        hkGeomEdgeAngle* e = &list->m_data[i];
        if ((x87)e->m_angle - (x87)first > (x87)tolA)
            break;
        if (close.m_size == (close.m_capacityAndFlags & 0x7FFFFFFF))
            hkArrayUtil::reserveMore(&close, sizeof(hkGeomEdgeAngle));
        close.m_data[close.m_size].m_edge = e->m_edge;
        close.m_data[close.m_size].m_angle = e->m_angle;
        close.m_size++;
    }
    const hkVector4* pv = &base[edge->m_vertex];
    hkVector4 turned;
    turned.m_quad = dir->m_quad;
    hkQuadReal ab = hkGeom_subX87(a->m_quad, b->m_quad);
    if (first < tolA || (x87)8.0f - (x87)tolA < (x87)first)
        turned.m_quad = hkGeom_normalize3(hkGeom_cross(turned.m_quad, ab));
    else if (__builtin_fabsl((x87)first - (x87)4.0f) < (x87)tolA)
        turned.m_quad = hkGeom_normalize3(hkGeom_cross(ab, turned.m_quad));
    hkVector4 q;
    q.m_quad = hkGeom_cross(turned.m_quad, ab) + pv->m_quad;
    hkVector4 ea;
    hkVector4 eb;
    if (pv == a) {
        ea.m_quad = q.m_quad;
        eb.m_quad = pv->m_quad;
    } else {
        ea.m_quad = pv->m_quad;
        eb.m_quad = q.m_quad;
    }
    for (int i = 0; i < close.m_size; i++)
        close.m_data[i].m_angle =
            (f32)hkGeom_wrapAngle_001B8860(tol, &base[close.m_data[i].m_edge->m_vertex], &turned, &ea, &eb);
    if (close.m_size > 1)
        hkGeom_quickSortEdgeAngles_001B7990(close.m_data, 0, close.m_size - 1, hkGeom_lessAngle_001B7670);
    list->m_data[0].m_edge = close.m_data[0].m_edge;
    list->m_data[0].m_angle = close.m_data[0].m_angle;
    list->m_data[0].m_angle = first;
    hkArray_setSize(*list, 1);
    hkArray_free(close);
}

// The angles of the hull's edges around the vertex of edge's twin (the ring of
// edges leaving it) for the wrap around a - b with the plane normal dir (4
// for the excluded vertex), sorted, ties resolved.
// Rings of the tetrahedron (around the start of h3, h9, h0 or h7: three
// neighbours), the excluded vertex one of them or not; a one-edge hull; the
// list empty or not, its capacity enough or not (reserve).
// PON_TEST: args=0x40700100,0x40A00100,{0x40600000|0x40600010},{0|1|2|4|7},{0x40A00128|0x40A00158|0x40A00110|0x40A00148},0x4D000000,{0x4D000010|0x4D000070|0x4D000020},0x40300100
// PON_TEST: ret=void seeds=128
// PON_TEST: use=tetra use=points use=dirs use=tol use=mem execute=0x001B8860 execute=0x001B7990
// PON_TEST: poke=0x40A00108:{12|12|12|1} poke=0x40300100:0x40400000 poke=0x40300104:{0|2}
// PON_TEST: poke=0x40300108:{0x80000010|2|0x80000000|5}
PON_FUNC(0x001BB6C0) void hkGeom_collectWrapAngles_001BB6C0(const hkGeomConvexHullTolerances* tol,
                                                            const hkGeomHull* hull, const hkVector4* dir,
                                                            u16 excludedVertex, const hkGeomEdge* edge,
                                                            const hkVector4* a, const hkVector4* b,
                                                            hkArray<hkGeomEdgeAngle>* list) {
    if (hull->m_edges.m_size == 1)
        return;
    hkGeomEdge* edges = hull->m_edges.m_data;
    hkVector4* base = hull->m_vertexBase;
    hkGeomEdge* start = &edges[edge->m_twin];
    hkGeomEdge* e = start;
    do {
        f32 angle;
        if (e->m_vertex == excludedVertex)
            angle = 4.0f;
        else
            angle = (f32)hkGeom_wrapAngle_001B8860(tol, &base[e->m_vertex], dir, a, b);
        int n = list->m_size;
        int cap = list->m_capacityAndFlags & 0x7FFFFFFF;
        if (cap < n + 1) {
            cap += cap;
            if (n + 1 >= cap)
                cap = n + 1;
            hkArrayUtil::reserve(list, cap, sizeof(hkGeomEdgeAngle));
        }
        hkGeomEdgeAngle* entry = &list->m_data[n];
        list->m_size = n + 1;
        entry->m_edge = e;
        entry->m_angle = angle;
        e = &edges[edges[e->m_next].m_twin];
    } while (e != start);
    if (list->m_size > 1)
        hkGeom_quickSortEdgeAngles_001B7990(list->m_data, 0, list->m_size - 1, hkGeom_lessAngle_001B7670);
    hkGeom_resolveAngleTies_001BAE10(tol, hull, dir, edge, a, b, list);
}

// ---- the seam ------------------------------------------------------------------------------------
// Marks the faces reachable from start (through twins of unmarked edges) with
// state; false when a face meets an edge marked 1 or 3 other than state (2
// stays when state is 3).
// From tetrahedron edges with marks (consistent or not) or the 130-edge face
// (the stack outgrows its place: reserveMore with a new block, memCpy for real,
// the block freed), states 1 / 3.
// PON_TEST: args=0x40F00000,0x40C01000,{0x40C00000|0x40C00018|0x40C00040|0x40C00050|0x40C00060|0x40C00060},{1|3}
// PON_TEST: ret=ptr use=fan use=mem seeds=128 shallow=0x00184D90 execute=0x00185250 stub=0x00182EE0:0x40900000
PON_FUNC(0x001BB1C0) hkBool* hkGeom_floodFillEdgeInfo_001BB1C0(hkBool* result, hkGeomHull* hull, hkGeomEdge* start,
                                                               int state) {
    hkGeomEdge* edges = hull->m_edges.m_data;
    hkInplaceArray<hkGeomEdge*, 128> stack;
    stack.m_data[0] = start;
    stack.m_size = 1;
    do {
        hkGeomEdge* cur = stack.m_data[--stack.m_size];
        hkGeomEdge* e = cur;
        do {
            e = &edges[e->m_next];
            u32 info = e->m_info;
            if (info == 1 || info == 3) {
                if (info != (u32)state) {
                    result->m_bool = 0;
                    goto done;
                }
                e->m_info = (u16)state;
            } else if (info == 2) {
                if (state != 3)
                    e->m_info = (u16)state;
            } else {
                e->m_info = (u16)state;
            }
        } while (e != cur);
        e = cur;
        do {
            hkGeomEdge* next = &edges[e->m_next];
            hkGeomEdge* twin = &edges[next->m_twin];
            if (twin->m_info == 0) {
                if (stack.m_size == (stack.m_capacityAndFlags & 0x7FFFFFFF))
                    hkArrayUtil::reserveMore(&stack, sizeof(hkGeomEdge*));
                stack.m_data[stack.m_size] = twin;
                stack.m_size++;
            }
            e = next;
        } while (e != cur);
    } while (stack.m_size != 0);
    result->m_bool = 1;
done:
    hkArray_free(stack);
    return result;
}

// The band's edges on one hull (m_edgeA for the left hull, else m_edgeB).
static inline hkGeomEdge* hkGeomBridge_edge(const hkGeomBridge* b, u8 isLeft) {
    return isLeft ? b->m_edgeA : b->m_edgeB;
}

// Classifies the hull's edges by the band: the band's edges (their twins on the
// left hull) 3, the other side of each 1 (or 2 when it is a band edge too); then
// faces flood filled from them (1: kept, 3: dropped). True when the
// classification is consistent and every edge got a mark.
// Bands over the tetrahedron (0x40300100, 1-6 entries: the horizon around face
// 1-2-4 from either side, with repeats, edges and their twins (an edge and its
// twin alone: both seam edges, the rest flood filled as dropped), stray edges)
// for the left or the right hull; the flood fill runs for real.
// The last flood fill (all band edges marked 2, some edge unmarked) cannot run
// with ok already false nor fail (dead=0x001BB667-0x001BB667, its `xor al, al`):
// every band edge marked 2 means every band edge is the twin of a band edge, so
// the band is closed under twin (twin is injective), no edge got the mark 1
// (only band edges' twins / band edges outside that set get it), the third
// loop started no flood fill (it needs a 1, or a 3 left on a twin) so ok is
// still 1, and a state-3 flood fill fails only on a 1 (hulls whose indices stay
// inside their edge array).
// PON_TEST: args=0x40F00000,0x40A00100,0x40100110,{0|1},0x40300100 ret=ptr use=tetra use=mem seeds=256 dead=0x001BB667-0x001BB667
// PON_TEST: execute=0x001BB1C0 poke=0x40300100:0x40400000 poke=0x40300104:{4|4|6|1|3|6|2|2}
// PON_TEST: poke=0x40400000:{0x40A00158|0x40A00158|0x40A00128} poke=0x40400004:{0x40A00118|0x40A00118|0x40A00158}
// PON_TEST: poke=0x40400010:{0x40A00158|0x40A00168|0x40A00120} poke=0x40400014:{0x40A00130|0x40A00118}
// PON_TEST: poke=0x40400020:{0x40A00160|0x40A00158} poke=0x40400024:{0x40A00130|0x40A00148}
// PON_TEST: poke=0x40400030:{0x40A00168|0x40A00160} poke=0x40400034:{0x40A00148|0x40A00168|0x40A00130}
// PON_TEST: poke=0x40400040:{0x40A00168|0x40A00120} poke=0x40400044:{0x40A00148|0x40A00160}
// PON_TEST: poke=0x40400050:{0x40A00158|0x40A00110} poke=0x40400054:{0x40A00118|0x40A00120}
PON_FUNC(0x001BB350) hkBool* hkGeom_classifySeamEdges_001BB350(hkBool* result, hkGeomHull* hull,
                                                               const hkGeomEdge* otherEdges, u8 isLeft,
                                                               const hkArray<hkGeomBridge>* bridges) {
    hkGeomEdge* edges = hull->m_edges.m_data;
    for (int i = 0; i < hull->m_edges.m_size; i++)
        hull->m_edges.m_data[i].m_info = 0;
    hkGeomEdge* prev = hkGeomBridge_edge(&bridges->m_data[0], isLeft);
    int count = 0;
    for (int i = bridges->m_size - 1; i >= 0; i--) {
        hkGeomEdge* e = hkGeomBridge_edge(&bridges->m_data[i], isLeft);
        if (e != prev) {
            count++;
            prev = e;
            hkGeomEdge* h = isLeft ? &edges[e->m_twin] : e;
            if (h->m_info == 3) {
                result->m_bool = 0;
                return result;
            }
            h->m_info = 3;
        }
    }
    if (count == 0) {
        result->m_bool = 1;
        return result;
    }
    prev = hkGeomBridge_edge(&bridges->m_data[0], isLeft);
    for (int i = bridges->m_size - 1; i >= 0; i--) {
        hkGeomEdge* e = hkGeomBridge_edge(&bridges->m_data[i], isLeft);
        if (e != prev) {
            prev = e;
            hkGeomEdge* h = isLeft ? e : &edges[e->m_twin];
            u32 info = h->m_info;
            if (info == 0) {
                h->m_info = 1;
            } else if (info == 1) {
                result->m_bool = 0;
                return result;
            } else if (info == 3) {
                h->m_info = 2;
            }
        }
    }
    u8 ok = 1;
    prev = hkGeomBridge_edge(&bridges->m_data[0], isLeft);
    for (int i = bridges->m_size - 1; i >= 0; i--) {
        hkGeomEdge* e = hkGeomBridge_edge(&bridges->m_data[i], isLeft);
        if (e != prev) {
            prev = e;
            hkGeomEdge* h = isLeft ? e : &edges[e->m_twin];
            if (h->m_info == 1) {
                hkBool r;
                ok = ok && hkGeom_floodFillEdgeInfo_001BB1C0(&r, hull, h, 1)->m_bool;
            }
            hkGeomEdge* t = &edges[h->m_twin];
            if (t->m_info == 3) {
                hkBool r;
                ok = ok && hkGeom_floodFillEdgeInfo_001BB1C0(&r, hull, t, 3)->m_bool;
            }
        }
    }
    prev = hkGeomBridge_edge(&bridges->m_data[0], isLeft);
    for (int i = bridges->m_size - 1; i >= 0; i--) {
        hkGeomEdge* e = hkGeomBridge_edge(&bridges->m_data[i], isLeft);
        if (e == prev)
            continue;
        prev = e;
        hkGeomEdge* h = isLeft ? e : &edges[e->m_twin];
        if (h->m_info != 2)
            continue;
        u8 allSeam = 1;
        hkGeomEdge* p2 = hkGeomBridge_edge(&bridges->m_data[0], isLeft);
        for (int k = bridges->m_size - 1; k >= 0; k--) {
            hkGeomEdge* f = hkGeomBridge_edge(&bridges->m_data[k], isLeft);
            if (f != p2) {
                p2 = f;
                if (f->m_info != 2) {
                    allSeam = 0;
                    break;
                }
            }
        }
        u8 anyFree = 0;
        for (int k = 0; k < hull->m_edges.m_size; k++) {
            if (hull->m_edges.m_data[k].m_info == 0) {
                anyFree = 1;
                break;
            }
        }
        if (allSeam && anyFree) {
            hkBool r;
            ok = ok && hkGeom_floodFillEdgeInfo_001BB1C0(&r, hull, h, 3)->m_bool;
        }
    }
    for (int k = 0; k < hull->m_edges.m_size; k++)
        ok = ok && hull->m_edges.m_data[k].m_info != 0;
    result->m_bool = ok;
    return result;
}

// Looks for a candidate whose parent chain returns to its own edges and vertex
// (a closed band): the chain (the candidate's edges first) into out when both
// hulls classify consistently by it; out empty when none does.
// The tetrahedron (left) and the prism's right triangle; candidates at
// 0x40400000 (20 bytes each): c0 = (h9, f0, vertex 5) whose chain returns to
// (h9, f0, 5) around face 1-2-4 (both hulls consistent), c1 = (h10, f0, 3)
// whose chain closes inconsistently on the left; vertices / edges varied so
// chains do not close; the classification and flood fill run for real.
// PON_TEST: args=0x40A00100,0x40100100,0x40300100,0x40500100 ret=void use=tetra use=prism use=mem seeds=128
// PON_TEST: execute=0x001BB350 poke=0x40300100:0x40400000 poke=0x40300104:{2|2|1|0}
// PON_TEST: poke=0x40500100:0x40600200 poke=0x40500104:{0|5} poke=0x40500108:{0x80000080|0|1}
// PON_TEST: poke=0x40400000:0x40A00158 poke=0x40400004:0x40100110 poke=0x40400008:0x4040003C poke=0x4040000C:{5|5|6}
// PON_TEST: poke=0x40400014:0x40A00160 poke=0x40400018:0x40100110 poke=0x4040001C:0x40400028 poke=0x40400020:3
// PON_TEST: poke=0x40400028:0x40A00168 poke=0x4040002C:0x40100110 poke=0x40400030:0x40400050 poke=0x40400034:1
// PON_TEST: poke=0x4040003C:0x40A00168 poke=0x40400040:0x40100110 poke=0x40400044:0x40400050 poke=0x40400048:2
// PON_TEST: poke=0x40400050:0x40A00160 poke=0x40400054:0x40100110 poke=0x40400058:0x40400064 poke=0x4040005C:3
// PON_TEST: poke=0x40400064:0x40A00158 poke=0x40400068:{0x40100110|0x40100110|0x40100120} poke=0x4040006C:0 poke=0x40400070:5
PON_FUNC(0x001BB7E0) void hkGeom_findClosedBand_001BB7E0(hkGeomHull* left, hkGeomHull* right,
                                                         const hkArray<hkGeomWrapCandidate>* cands,
                                                         hkArray<hkGeomBridge>* out) {
    for (int i = 0; i < cands->m_size; i++) {
        out->m_size = 0;
        const hkGeomWrapCandidate* c = &cands->m_data[i];
        hkArray_setSize(*out, 1);
        out->m_data[0].m_edgeA = c->m_edgeA;
        out->m_data[0].m_edgeB = c->m_edgeB;
        for (const hkGeomWrapCandidate* p = (const hkGeomWrapCandidate*)c->m_parent; p != 0;
             p = (const hkGeomWrapCandidate*)p->m_parent) {
            if (p->m_edgeA == c->m_edgeA && p->m_edgeB == c->m_edgeB && p->m_vertex == c->m_vertex) {
                hkBool okLeft;
                hkGeom_classifySeamEdges_001BB350(&okLeft, left, right->m_edges.m_data, 1, out);
                hkBool okRight;
                hkGeom_classifySeamEdges_001BB350(&okRight, right, left->m_edges.m_data, 0, out);
                if (okLeft.m_bool && okRight.m_bool)
                    return;
            }
            int n = out->m_size;
            int cap = out->m_capacityAndFlags & 0x7FFFFFFF;
            if (cap < n + 1) {
                cap += cap;
                if (n + 1 >= cap)
                    cap = n + 1;
                hkArrayUtil::reserve(out, cap, sizeof(hkGeomBridge));
            }
            out->m_size = n + 1;
            out->m_data[n].m_edgeA = p->m_edgeA;
            out->m_data[n].m_edgeB = p->m_edgeB;
        }
    }
    out->m_size = 0;
}

// ---- the merge ------------------------------------------------------------------------------------
// The memory manager's stack: nbytes from the current block, else a new one.
static inline void* hkGeom_stackAllocate(int nbytes) {
    hkMemory* mem = g_hkMemory_0037B1A0;
    if (mem->m_stackFree < nbytes)
        return mem->allocateStack(nbytes);
    void* p = mem->m_stackCurrent;
    mem->m_stackCurrent += nbytes;
    mem->m_stackFree -= nbytes;
    return p;
}
static inline void hkGeom_stackDeallocate(void* p, int nbytes) {
    hkMemory* mem = g_hkMemory_0037B1A0;
    if ((u8*)p == mem->m_stackData || mem->m_stackData == 0) {
        mem->deallocateStack(p, nbytes);
    } else {
        mem->m_stackCurrent -= nbytes;
        mem->m_stackFree += nbytes;
    }
}

// The hull of left and right (left's points first) into out: 0 when merged
// (or when both were points / segments), 1 when no band closed.
// Hulls: the prism's left triangle, the tetrahedron or a point (left); the
// prism's right triangle, a point or an array of -20 edges (no rounds: the
// "no band" return). The degenerate pairs and the bridge run for real. Each
// round's list is a block of the memory stack: the first inline at 0x4C000000,
// then allocateStack's 0x4C100000 (B) and 0x4C000000 (A) in turn; A and B hold poked
// candidates whose parent is the edge (0, 0, 0) - (1, 0, 0) and whose new
// point is (2, 0.0010000004, 0) (unit edges within 1e-6 of parallel but not of
// equal: the sum / difference normal), (1, 1e-4, 0) (first fallback), (2, 0, 0)
// (difference 0: the previous direction), (0.5, 0, 0) (sum 0), (0, 1, 0) or
// (1, 1, 0) (normal); the wrap's lists come from stubs (sizes by out=), the
// band closes after a random number of rounds (beyond the limit; the wrap
// tolerance 0.90909094 times 1.1 is above 1 only unrounded; beyond the 64
// lists in place: reserveMore with a new block); its capacity, the angle
// lists' and the wrap lists' owned or not (out=).
// The first array is in place for one candidate and only its storage escapes
// (to 0x001B8640), so its release never runs: dead=0x001BC30B-0x001BC329 and,
// on the "no band" path (reached only when the loop never ran, so no array
// grew), dead=0x001BC34F-0x001BC36D, 0x001BC380-0x001BC39C, 0x001BC3B5-0x001BC3D3.
// PON_TEST: args=0x40700100,{0x40000100|0x40A00100|0x40D00100},{0x40100100|0x40100100|0x40D00200|0x40D00300},0x40F00100
// PON_TEST: ret=int seeds=128 use=points use=prism use=tetra use=mem
// PON_TEST: dead=0x001BC30B-0x001BC329 dead=0x001BC34F-0x001BC36D dead=0x001BC380-0x001BC39C dead=0x001BC3B5-0x001BC3D3
// PON_TEST: execute=0x001B7E90 execute=0x001B8640 shallow=0x00184D90 execute=0x00185250 stub=0x00182EE0:0x40900000
// PON_TEST: deref=0x001BB6C0:2:16 deref=0x001B90B0:0:4
// PON_TEST: stub=0x00182C40:0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000/0x4C100000/0x4C000000
// PON_TEST: out=0x001BB6C0:7@8:{0x80000040|0x80000040|0x10} out=0x001B90B0:4@4:{1|2|3} out=0x001B90B0:4@8:{0x80000010|0x80000010|0x14} out=0x001BB7E0:3@4:{0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|1} out=0x001BB7E0:3@8:{0x80000080|0x80000080|0x10}
// PON_TEST: poke=0x40700108:0x368637BD poke=0x40700120:{0x322BCC77|0x3F733333|0x3F000000|0x3F68BA2F}
// PON_TEST: poke=0x4E000008:0x4C000000 poke=0x4E00000C:{0x150|0x100} poke=0x4E000014:{0xFFFFFFFF|0|0x4C000000}
// PON_TEST: poke=0x4D000100:0x40000000 poke=0x4D000104:0x3A831272 poke=0x4D000108:0 poke=0x4D00010C:0
// PON_TEST: poke=0x4D000110:0x3F800000 poke=0x4D000114:0x38D1B717 poke=0x4D000118:0 poke=0x4D00011C:0
// PON_TEST: poke=0x4D000120:0x3F000000 poke=0x4D000124:0 poke=0x4D000128:0 poke=0x4D00012C:0
// PON_TEST: poke=0x40F00100:0x4D000000 poke=0x40F00104:0x40F00110 poke=0x40F00108:0 poke=0x40F0010C:0x80000080
// PON_TEST: poke=0x40D00100:0x4D000000 poke=0x40D00104:0x40D00110 poke=0x40D00108:1 poke=0x40D0010C:0x80000080
// PON_TEST: poke=0x40D00110:9 poke=0x40D00114:0
// PON_TEST: poke=0x40D00200:0x4D000000 poke=0x40D00204:0x40D00210 poke=0x40D00208:1 poke=0x40D0020C:0x80000080
// PON_TEST: poke=0x40D00210:8 poke=0x40D00214:0
// PON_TEST: poke=0x40D00300:0x4D000000 poke=0x40D00304:0x40100110 poke=0x40D00308:-20 poke=0x40D0030C:0x80000080
// PON_TEST: poke=0x40E00000:0 poke=0x40E00008:1 poke=0x40E00010:2 poke=0x40E00018:3 poke=0x40E00050:10
// PON_TEST: poke=0x40E00080:16 poke=0x40E00088:17 poke=0x40E00090:18
// PON_TEST: poke=0x40E00100:0x40E00000 poke=0x40E00104:0x40E00008 poke=0x40E00108:0 poke=0x40E0010C:0 poke=0x40E00110:0
// PON_TEST: poke=0x4C00000C:0x40E00000 poke=0x4C000010:{0x40E00080|0x40E00088} poke=0x4C000014:0x40E00100 poke=0x4C000018:1
// PON_TEST: poke=0x4C00001C:0 poke=0x4C000020:0x40E00000 poke=0x4C000024:{0x40E00050|0x40E00090|0x40E00010}
// PON_TEST: poke=0x4C000028:0x40E00100 poke=0x4C00002C:2 poke=0x4C000030:0 poke=0x4C000034:{0x40E00000|0x40E00018}
// PON_TEST: poke=0x4C000038:{0x40E00080|0x40E00010} poke=0x4C00003C:0x40E00100 poke=0x4C000040:3 poke=0x4C000044:0
// PON_TEST: poke=0x4C10000C:0x40E00000 poke=0x4C100010:{0x40E00090|0x40E00080} poke=0x4C100014:0x40E00100 poke=0x4C100018:1
// PON_TEST: poke=0x4C10001C:0 poke=0x4C100020:0x40E00000 poke=0x4C100024:{0x40E00010|0x40E00088|0x40E00050}
// PON_TEST: poke=0x4C100028:0x40E00100 poke=0x4C10002C:2 poke=0x4C100030:0 poke=0x4C100034:{0x40E00018|0x40E00000}
// PON_TEST: poke=0x4C100038:{0x40E00050|0x40E00080} poke=0x4C10003C:0x40E00100 poke=0x4C100040:3 poke=0x4C100044:0
PON_FUNC(0x001BB940) int hkGeom_mergeHulls_001BB940(const hkGeomConvexHullTolerances* tol, hkGeomHull* left,
                                                    hkGeomHull* right, hkGeomHull* out) {
    out->m_vertexBase = left->m_vertexBase;
    hkBool degenerate;
    if (hkGeom_mergeDegenerateHulls_001B7E90(&degenerate, tol->m_08, left, right, out)->m_bool)
        return 0;
    hkVector4* base = left->m_vertexBase;
    hkInplaceArray<hkGeomWrapCandidate, 1> first;
    first.m_size = 1;
    hkVector4 plane;
    hkGeom_findBridge_001B8640(left, right, first.m_data, &plane);
    hkVector4 prevDir;
    prevDir.m_quad = plane.m_quad;
    hkInplaceArray<hkGeomWrapList*, 64> lists;
    int limit = right->m_edges.m_size + left->m_edges.m_size + 2;
    f32 wrapTolerance = tol->m_20;
    hkInplaceArray<hkGeomBridge, 128> band;
    hkArray<hkGeomWrapCandidate>* cur = &first;
    int round = 0;
    if (limit * 3 > 0) {
        for (;;) {
            if (round > limit) {
                x87 t = (x87)wrapTolerance * (x87)1.1f;
                wrapTolerance = (f32)t;
                if (t > (x87)1.0f)
                    limit++;
            }
            hkGeomWrapList* next = new (hkGeom_stackAllocate(0x150)) hkGeomWrapList;
            if (lists.m_size == (lists.m_capacityAndFlags & 0x7FFFFFFF))
                hkArrayUtil::reserveMore(&lists, sizeof(hkGeomWrapList*));
            lists.m_data[lists.m_size] = next;
            lists.m_size++;
            for (int j = 0; j < cur->m_size; j++) {
                hkGeomWrapCandidate* c = &cur->m_data[j];
                hkInplaceArray<hkGeomEdgeAngle, 64> anglesLeft;
                hkInplaceArray<hkGeomEdgeAngle, 64> anglesRight;
                const hkVector4* pa = &base[c->m_edgeA->m_vertex];
                const hkVector4* pb = &base[c->m_edgeB->m_vertex];
                hkQuadReal dir;
                if (c->m_parent != 0) {
                    const hkGeomWrapCandidate* parent = (const hkGeomWrapCandidate*)c->m_parent;
                    const hkVector4* q0 = &base[parent->m_edgeA->m_vertex];
                    const hkVector4* q1 = &base[parent->m_edgeB->m_vertex];
                    const hkVector4* r = q0 != pa ? pa : pb;
                    hkQuadReal u1 = hkGeom_normalize3(hkGeom_subX87(q1->m_quad, q0->m_quad));
                    hkQuadReal u2 = hkGeom_normalize3(hkGeom_subX87(r->m_quad, q0->m_quad));
                    hkQuadReal nrm = hkGeom_cross(u1, u2);
                    if (hkGeom_dot3(nrm, nrm) < 1e-6f) {
                        hkQuadReal u3 = hkGeom_normalize3(hkGeom_subX87(r->m_quad, q1->m_quad));
                        nrm = hkGeom_cross(u1, u3);
                        if (hkGeom_dot3(nrm, nrm) < 1e-6f) {
                            hkQuadReal sum = hkGeom_addX87(u3, u1);
                            hkQuadReal diff = hkGeom_subX87(u1, u3);
                            if (hkGeom_dot3(diff, diff) < 1e-6f || hkGeom_dot3(sum, sum) < 1e-6f) {
                                nrm = prevDir.m_quad;
                            } else {
                                hkQuadReal us = hkGeom_normalize3(sum);
                                hkQuadReal ud = hkGeom_normalize3(diff);
                                nrm = hkGeom_cross(ud, us);
                            }
                        }
                    }
                    dir = hkGeom_normalize3(nrm);
                } else {
                    dir = plane.m_quad;
                }
                hkVector4 dirv;
                dirv.m_quad = dir;
                prevDir.m_quad = dir;
                hkGeom_collectWrapAngles_001BB6C0(tol, left, &dirv, (u16)c->m_vertex, c->m_edgeA, pa, pb,
                                                  &anglesLeft);
                hkGeom_collectWrapAngles_001BB6C0(tol, right, &dirv, (u16)c->m_vertex, c->m_edgeB, pa, pb,
                                                  &anglesRight);
                hkGeom_addWrapCandidates_001B90B0(&wrapTolerance, c, &anglesLeft, &anglesRight, next);
                hkArray_free(anglesRight);
                hkArray_free(anglesLeft);
            }
            if (next->m_size > 1)
                hkGeom_quickSortWrapCandidates_001B77F0(next->m_data, 0, next->m_size - 1, hkGeom_lessKey_001B76A0);
            cur = next;
            hkGeom_findClosedBand_001BB7E0(left, right, next, &band);
            if (band.m_size != 0)
                break;
            round++;
        }
    }
    for (int k = lists.m_size - 1; k >= 0; k--) {
        hkArray_free(*lists.m_data[k]);
        hkGeom_stackDeallocate(lists.m_data[k], 0x150);
    }
    lists.m_size = 0;
    if (band.m_size == 0) {
        hkArray_free(band);
        hkArray_free(lists);
        hkArray_free(first);
        return 1;
    }
    hkGeom_stitchHulls_001BAA60(left, right, &band, out);
    hkArray_free(band);
    hkArray_free(lists);
    hkArray_free(first);
    return 0;
}
