## Louie\LouieTextSource.cpp (`0x00147582`–`0x001480CA`, `src/Louie/LouieTextSource.cpp`)

- **observed** Bounds: `.rdata` "\force_subtitle_on" (`0x002A98DC`) through
  "louie_text_file"; `.data` `0x002D863C` (tag table) / `0x002D8640` (count).
  `0x00147582`–`0x0014780A` lie before the `__FILE__` user `0x001478AD` but use
  the same types; LouieViewport.cpp starts at `0x001480CB`.
- **observed** The text source (`0x0030F914`, 0x28 bytes): a tree of groups
  (0x4C-byte nodes, payload 0x38: LangName, a font id that stays -1, FontFile
  made into "...\Text\<file>", the group id twice, a tree of texts) keyed by
  group id, the file version (+0x20) and a lazily created empty string for
  missing texts (+0x24). Texts (0x20-byte nodes, payload: UTF-16 text in an
  SUString, Sound ID, tag flags) are keyed by text id (numbered in order for
  files older than version 26). Files are serialiser files with id "Glyph",
  version 28; newer versions are refused (-1).
- **observed** The trees are instances of the SUTree.h template (pooled nodes
  allocated with `new[]` and a count cookie at SUTree.h line 950, blocks of
  `m_growBy` = 10, an overflow tree allocated at line 0x2A6, free list through
  `right`); written once here as `LouieTree<T>` (Insert is shared, folded).
- **quirk** `GetText`: when the group exists but neither the text id nor the
  fallback 0x76 is in it, it returns the group's first text, and for an empty
  group the address 0x14 (the iterator's NULL node plus the payload offset);
  only a missing group gives the empty string and the warning.
- **quirk** `LouieTextGroup::Serialise` empties a text before testing its
  pointer for NULL.
- **harness** `sfSerialiser::BeginBlock`/`EndBlock` are `jmp`s through the
  stream vftable: their `ret 4` is given in `config/stub_stack_bytes.d/LouieTextSource.tsv`.
  The file version is read by `sfFileHeader::Serialise` (run `shallow=`)
  through the stream's virtual SerialiseInt, whose stub writes it (`out=`).
  `GetFreeNode` loops forever when a stubbed Grow adds nothing; the tests poke
  `m_growBy` with the address of the block's free list so that the stub's
  `out=` value supplies a node.
- **complete** 27 functions VALIDATED.
