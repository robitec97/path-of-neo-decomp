## CChain<T> instances at the start of .text (`ChainInstances.cpp`), `0x000116EC`–`0x00016F5C`

- **observed** RTTI names seven `CChain<T>` instances whose vftables sit together
  in `.rdata` (`0x0027EAF4` CDiskManRequestFront, `0x0027EB44` CDiskManFrontFile,
  `0x0027EB84` CNP3Preset, `0x0027EBC4` CNP3PresetData, `0x0027EC04`
  CNP3SampleInstance, `0x0027EC44` CNP3PresetInstance, `0x0027EC84`
  CNP3SequenceInstance), right after the AI tutorial script's float constants
  (`0x0027EAC4`–`0x0027EAE8`). Every slot points into `0x000116EC`–`0x00016F5C`
  or to code folded with other instances. No `CTrain<T>` instance is in the block
  (CTrain<CNP3Preset> / <CNP3PresetData> exist in RTTI, vftables `0x0028CF44` /
  `0x0028CF94`, elsewhere).
- **observed** Per instance: link destructor (8 bytes, `add ecx, 0xC; jmp
  ~T`), link vector deleting destructor, NP3Delete<link>, shutdown, ~CChain
  (out of line: vptr + `jmp shutdown`), get, getLink, getElement, getLinkFast,
  remove, move, swap, find, operator==, getCapacity, getNext, allocateLinks,
  NP3New<link>, CChainLink() (out of line), then, after all seven, the vector
  deleting destructors, operator= / setup pairs, and add / grow /
  NP3New<CChain> / CChain() groups. The block therefore runs to `0x00016F5C`:
  the CNP3SequenceInstance grow / NP3New / constructor (`0x00016D90`,
  `0x00016E8F`, `0x00016F2E`) lie past the assigned range end `0x00016D8F` and
  are reconstructed here (the level scripts start at `0x00016F5D`).
- **observed** The code equals Heap.cpp's CChain<CHeapRecord> instance except
  for inlining: `isEmpty()` is inlined (`getCount() == 0`) in remove/find, the
  link destructor is called out of line, and add() calls an out-of-line
  `CChainLink<T>::setData` (`m_data = data; return m_data == data`, both
  virtual calls on the payload) instead of inlining it; for CNP3PresetData
  (non-virtual operator= `0x000D18BD`, inline operator== on the halfword at +0)
  it is inlined, as for CHeapRecord. MSVC called the payload's operator= /
  operator== virtually (no devirtualization): the reconstruction goes through
  pointers so clang keeps the calls virtual.
- **observed** Link sizes 0x40 / 0x7C / 0xCC / 0x1C / 0xA0 / 0x100 / 0x94, so
  the payloads are 0x34 / 0x70 / 0xC0 / 0x10 / 0x94 / 0xF4 / 0x88 bytes. The
  payload's operator= / operator== are vftable slots 3/4 (CDiskManRequestFront),
  1/2 (CDiskManFrontFile, CNP3Preset), 25/26 (the three CNP3Instance-derived
  classes; CNP3Instance has 25 slots, slot 26 is one folded body `0x000EB872`).
- **observed** Folded code (one definition each, the other instances' symbols in
  `config/symbols.d/ChainInstances.tsv`): allocLink `0x00015BAC` (every CChain
  instance, also CHeapRecord / CDiskManCacheSlot*), getFirst `0x00013833`,
  operator[] `0x00014878` (vftable slot 3 of every instance: `jmp [eax+0x14]`),
  findData `0x00014536` (slot 12 of every instance), setData `0x00015ECE`
  (CDiskManFrontFile, CNP3Preset) and `0x000167A5` (the three instance classes),
  NP3Delete<CChain<T>> `0x000D8EED` (other file). Each is defined for the
  instance in whose part of the block the kept copy lies (hypothesis: the
  linker kept the first copy it met). `CChainLink<CDiskManRequestFront>::setData`
  is `0x000DD0D5` (another file's range). Slots 6 (append, `0x000F18C8`) and 11
  (findIndex, `0x0014B2B4`) are folded copies elsewhere.
- **observed** `0x00011724` (`jmp 0x000E449A`) is an out-of-line class-level
  `operator delete[]` (folded); vector deleting destructors `0x000C7DFA`,
  `0x000C7E45`, `0x000DD9D1` call it. Whose it is is unknown
  (`NP3_ClassDeleteArray_00011724`).
- **inferred** The instances are COMDATs of the first object of the link (the
  AI tutorial script, see AITutorialScript.md, whose .rdata precedes the
  vftables); the game-side file that included the NoisePilot3 headers is not
  identified. "ChainInstances" is a name of convenience.
- **hypothesis** Names: `setData`, `getLinkFast`, `findData`, the CNP3* views'
  members and all CChain member names except compare are descriptive (Chain.h).
- **reconstruction** The member bodies are written once (`NP3ChainImpl` in
  `Heap/ChainImpl.h`, forced inline) and bound per instance with explicit
  specializations (declared up front in ChainInstances.h); the out-of-line
  ~CChain and CChainLink() are validated as generated functions from explicit
  instantiations. Chain.h gained `CChainLink::setData` (declaration only).
  The CNP3 element classes were minimal views at first; since the naming
  pass ChainInstances.h includes their full headers (NP3Preset.h,
  NP3SampleInstance.h, NP3PresetInstance.h, NP3SequenceInstance.h).
- **harness** As in Heap.cpp, the original's register saves pushed right before
  a call (`push edi`) are counted as arguments of getCapacity (operator==),
  getFirst (operator=) and the link destructor (NP3Delete<link>): `argmask`
  hides them.
- **test design** Per instance, fixtures "chainXX" / "linksXX" / "otherXX" build
  a four-link chain (and a second one) with the payload vftable in each link, so
  the payload's operator= / operator== calls reach their real addresses (stubbed
  with chosen results); getLink/getFirst/getNext/get run for real where the
  function walks the list. setup avoids counts near 2^32 (they would link ~2^32
  links: a timeout in the original, the lazy-memory limit in the
  reconstruction); its overflow test is reached with growBy -2. Mutations
  checked on the shared bodies (unlink order, walk direction, block numbering,
  link setup, the growth comparison in operator==, allocLink, the allocation
  size, move's early exit, CNP3PresetData's halfword compare, setData's result).
- **complete** 189 functions (0x000116EC-0x00016F5C, incl. 0x00011724 and the
  three CNP3SequenceInstance members past 0x00016D8F) VALIDATED: 175 PON_FUNCs
  and 14 generated functions (`config/generated_functions.d/ChainInstances.tsv`).
  Heap.cpp and the NoisePilot3 files including Chain.h were re-validated after
  the Chain.h addition.
