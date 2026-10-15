## SG\SG_SXBackground.cpp (`0x0016C6A6`–`0x0016D3EA`, `src/SG/SG_SXBackground.cpp`)

- **observed** Bounds: follows SG_SX3ResourceManager.cpp; .rdata from the file path
  (`0x002AE1F0`) to "DefaultGamma" (`0x002AE2B4`); BSS `0x00340FA0`–`0x003415A0` (the default and
  NeoVision gamma ramps, 3 × 256 bytes each, and a flag). SG_SXBackgroundObject.cpp follows at
  `0x0016D3EB` (the boundary is a hypothesis: the sgObjectHeader strings and vftable sit between the
  two files' path strings).
- **observed** The level structures are Level3D2.cpp's: sectors (0xF0 bytes, objects at +0x68, active
  lists at +0xB0) of 0x90-byte objects (matrix, bounding sphere +0x40, flags +0x50, group +0x60,
  background object file +0x6C, vertex colours +0x78, sgObjectHeader +0x7C). SG_SX3ResourceManager.cpp
  calls the same structures zones / sections.
- **observed** Per object, sgProcessObjectHeader makes the sgObjectHeader and gives every render element
  of the object's model a colour vertex buffer (format 0x10000) of the object's vertex colours, read as
  bytes r, g, b, a and written 0xAARRGGBB, through the element's vertex remap when it has one.
  SGBg_LightObjects gathers up to three lights per lit object (SX2Light_Gather) and stores the
  ambient colour, the light colours (/255) and their positions in object space in the header.
- **observed** SGBg_LoadLevel resets both gamma palettes to the identity and sets the level up inside
  its own 2 MB XBStaticMemory block (g_xbMemoryMap keyed by the level). The std::map<u32, u32> and
  basic_string members used for that were instantiated here (`0x0016C7E3`–`0x0016D291`, plus
  string append `0x0016CBCC` and operator+ `0x0016D061`, which SG_ShaderManager_Xbox.cpp calls).
- **observed** /GL: SGBg_MarkAllSectorsLoaded keeps the level in ECX across the call to
  SGBg_IsStreamed (tests run the callee with `execute=`).
- **reconstruction** The map members are free `__thiscall` functions over XBMemory.h's XBMap (no edit
  of that header); the map _Insert's bool argument is declared u8 in config/callee_types.d (insert pushes
  a whole stack dword of a byte local). `_Buynode` keeps MSVC's NULL test of operator new's result.
- **harness** _Xran / _Xlen are stubs that return, so the string test keeps the counts after them small.
- **complete** 25 functions VALIDATED.
