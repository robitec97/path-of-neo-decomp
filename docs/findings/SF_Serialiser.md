# SF_Serialiser.cpp (`0x00117B53`–`0x001189A5`)

Source: `src/SF_FileSystem/SF_Serialiser.cpp`, `src/SF_FileSystem/SF_Serialiser.h`.
All 70 functions VALIDATED (67 `PON_FUNC`, 3 compiler-generated deleting destructors).

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\SF_FileSystem\SF_Serialiser.cpp" is used at `0x001181C6`,
  `0x0011861F`, `0x00118922`. The unit's `.rdata` is one run: the sfFileDataBlock vftable
  (`0x002A0B4C`), "%d ", "%f ", "{ ", "} ", the `sfStreamText::Label()` message, the `__FILE__`
  string, the sfStream / sfStreamBinary / sfStreamText / sfSerialiser vftables, then the
  sfFileHeader strings ("SetFileIdentifier", "MachineName: " ... "SHINY", "OC-MAJABURN"),
  followed directly by gameRimDialogLoader.cpp's strings.
- **inferred** sfFileDataBlock belongs to this unit (its vftable opens the run; no other file
  name appears between). It cannot be excluded that it is a separate small file linked just before.
- **observed** The unit ends at `0x001189A5`. `0x001189A6` (deletes the singleton `0x0030F770`),
  `0x001189BE` (8-byte constructor, inline in `0x00118AAB`) and `0x001189C6` ("Rim dialog loader:
  ..." messages, whose strings sit with gameRimDialogLoader.cpp's) belong to
  gameRimDialogLoader.cpp; **not reconstructed here** (outside this unit).
- **observed** Five dwords at `0x002A0B30` (5, 6, 9, 10, 0x45) between SUString's string and this
  unit's vftable are open-mode constants read by other files (`0x0016B96A` picks 5 or 0x45 for
  an `Open`); owner unknown, not used here.

## Classes (names from RTTI and messages; members descriptive)

- **observed** `sfFileBase` interface (vftable `0x00288D14`, 17 slots: Open, Close, IsOpen,
  Read, Write, Flush, Seek, GetLength, IsEOF, ?, Tell, ?, GetFileType, GetMode,
  GetCurrentData, ?). `sfFileDataBlock` (0x14 bytes) reads a memory block: Open(data, size,
  mode) is a new slot 17; Write returns 0; Seek origin 0 = relative, 1 = from the end,
  2 = absolute, clamped to [0, size]; Read and Seek do nothing once at the end (so a block
  cannot seek back from EOF).
- **observed** Open modes: bit 0 read, bit 1 write, bit 2 binary (`0x00118922` opens with
  `(write ? 2 : 1) | 4`); a stream reads when bit 0 of the file's mode is set.
- **observed** `sfStream` (0x34 bytes): reading flag +4, file +8, type +0xC (0 binary, 1 text),
  two 12-byte chunk buffers {data, size, pos} +0x10 (constructed through MSVC's vector
  constructor iterator `0x00011087` with the shared constructor `0x00066A8B`), current buffer
  +0x28, chunks read +0x2C, buffered flag +0x30. Slots 1–13 serialise a value (4/4/4/3/2/1
  floats, s32, u32, s16, u16, s8, u8, bool), 14–17 BeginBlock / EndBlock / Label / NewLine
  (empty in sfStream), 18 Serialise(data, size), 19–21 FillBuffer / FlushBuffer / Flush.
- **observed** The constructor sets `m_buffered = false` and then tests it after the virtual
  `GetMode` call, so the 0xC800-byte double buffering (refill by chunks, `-1` size when the file
  is exhausted) is dead code in this build. Write always flushes buffer 0, so with buffer 1
  current and full it would loop for ever (original bug, unreachable).
- **observed** `sfStreamBinary` (0x34): raw bytes. `sfStreamText` (0x38, indentation +0x34):
  values as "%d " / "%f " text, parsed back by reading characters up to and including white
  space (`strtol` base 0, `atof`); `Label` writes the label or reads as many characters and
  RIMTRACEs a mismatch (with an unterminated buffer); blocks are "{ name" / "} name" with tab
  indentation and "\r\n" line breaks; at most 0x100 bytes per Serialise. The text bool slot
  (13) is the int code (folded), so it reads and writes four bytes through a `bool*`.
- **observed** `sfSerialiser` (0x50): stream +4, file +8, 0x40 bytes +0xC cleared only by the
  file-block constructor (use unknown), owns-file flag +0x4C. Init news an sfStreamText (type 1)
  or sfStreamBinary; the third constructor argument is passed down to the stream and ignored.
  The name constructor (`0x00118922`) uses the new sfFile_SXSystem without a NULL test.
  Helpers write "label value newline"; `0x001184D9` (int) has 193 call sites.
- **observed** `sfFileHeader` (0x38): id[0x21], machine name[0x11], version. Serialise writes
  "SHINY", "BIN"/"TXT", "FileID: " id, "VersionNumber: ", "Date (d m y): ", "Time (h m s): ",
  "MachineName: " each followed by a line break; writing stamps "OC-MAJABURN" (a machine name)
  and the current date. The magic and type read back are not checked. SetFileIdentifier says
  "Only 16 chars allowed" but copies up to 32 and terminates at index 31.

## Compiler observations

- **observed** Identical code folding: binary slots 1–3, 6–8, 9–10, 11–13; text slots 1–3 and
  7/8/13; ~sfStreamBinary = ~sfStreamText (`jmp ~sfStream`) and their deleting destructors;
  `sfSerialiser::IsReading` = `sfFile_SXSystem::IsOpen` (slot 3 of its vftable points into this
  unit). The folded twins are defined in the source and mapped in `config/symbols.d`.
- **observed** Clang emits only `ud2` for the deleting destructor of an abstract class; MSVC
  puts a real one in sfStream's vftable. It is spelled out as
  `sfStream::ScalarDeletingDestructor` (`0x00118891`).
- **observed** Flags are bytes tested with `cmp byte, 0` and returned as stored
  (`IsReading` returns the raw byte): the reconstruction declares them `u8`.

## Tests and harness notes

- Stream tests use real objects: a buffered text/binary stream on an sfFileDataBlock with text
  in its buffers, and `execute=` of the original Serialise / FillBuffer / FlushBuffer chain, so
  written text, read values and file positions are compared in memory. Mutants (field order in
  the header, tab vs blank, strtol base, sign extension, label length, buffer switch, clamping,
  ownership test, size limit) fail. Not distinguishable: Write flushing buffer 0 vs the current
  buffer (differs only where the original never terminates).
- **harness** The dead buffered branch of the sfStream constructor is reached with a "file" that
  aliases the stream (fake vftables whose GetMode are the real setters `0x00162E74` /
  `0x000ED607`, executed), since only a call that writes the stream can set the flag.
- **harness** Before an indirect call MSVC may push ESI/EDI as register saves; the push counter
  takes them as the callee's arguments (GetLength `0x00162F17` "gets" two). The specs mask them
  (`argmask=0x00162F17:0:0`, `:1:0`).
- **harness** A stub cannot know how many bytes a garbage call target pops: in `0x00118922`'s
  NULL path the original calls through address 0, so the test pokes the sfFile_SXSystem vftable
  there. `0x001188C9` (`jmp`) gets its real `ret` size from `config/stub_stack_bytes.d`.
- **harness** CRT `sprintf("%f")` cannot run in emulation (its float-conversion pointers are set
  by `_cinit`); WriteFloat's test stubs it and writes the text with `out=`. `sprintf("%d")`
  and `strtol` run for real.
