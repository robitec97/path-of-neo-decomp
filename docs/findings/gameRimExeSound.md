# CGameRimExeSound file (`0x00129446`–`0x0012A006`)

Source: `src/unknown/gameRimExeSound.cpp`, `src/unknown/gameRimExeSound.h` (file name a hypothesis after
gameRimExeAI.cpp). 22 functions, all VALIDATED: 11 handlers, the constructor, 9 handlers and
`RegisterFunctions`.

## Bounds and function discovery

- **observed** The constructor (`0x00129942`, "SOUND", 0x19 slots, vftable `0x002A658C`; "RimExeSound",
  GamePointers +0x420) is not the first function: the handlers `0x00129446`-`0x00129941` (sound objects,
  IMS, reverb, command 0x17) precede it, after CGameRimExeRim::RegisterFunctions. Their strings
  (`0x002A5E84`-`0x002A6587`) precede the COL / vftable and the later handlers' strings follow "SOUND", the
  order a single file that defines those handlers above the constructor would give (inferred; a separate
  file cannot be ruled out). RegisterFunctions `0x00129EDD`-`0x0012A006` registers ids 1, 3-0x18 (0x0E and
  0x0F share RimSetupIMS).
- **observed** Three handlers are missing from the REA inventory (`0x0012965E` command 4, `0x001296CA`
  command 3, `0x00129E62` command 0x16); their bodies are in `config/function_overrides.d/gameRimExeSound.tsv`.

## Handlers

- **observed** Every handler checks its parameter count and types and logs "Rim...():" messages. Music
  (IMS: instance `0x0030AC38` from `0x000C87EE`, project table `0x0030AC30` with 0x20-byte names and count
  `0x0030AC34`), reverb (`0x000D8EA9`), the NP3 engine (`0x002EA6D8`) and the mix manager (`0x002EA6DC`) are
  NoisePilot3 objects; MSVC pushes the outer thiscall's arguments before calling the argument-less
  getter. Sound-bank commands and the IMS queries depend on DebugSettings +0x2E0.
- **observed** RimLoadSound (0x11) / LoadSoundRimExternal (0x18) load "Sound/NP3_PSTL_<name after the last
  backslash>.WAD" for the running / the named script when its +0x78 handle is -1 and CRim flag 0x8000 is
  clear: set 0x8000, load with callback `0x0012C5A7` (clears 0x2000; state 2 also resets the handle), set
  0x2000, and while the `0x002EED30` flag 0x20 is set wait for the *running* script's 0x2000 to clear
  (NP3 update, CDiskManFront::update(1), CSleeper::sleep(0x8234)) inside mix program 0x5D. External
  loading thus waits on the running script's flag, not the loaded one's (hypothesis: a hang unless both
  are the same script or the flag is already clear).
- **observed** Command 0x17 stores the sound object in GamePointers +0x5C4[params[0]] (index unchecked).
- **observed** Original slips (reproduced): RimStopMixManProgram logs the RimStartMixManProgram message
  for a wrong second parameter type; `loops == -1 ? -1 : loops` style no-ops (cmove) in StartIMSEx /
  StopIMS / the mix commands; StartReverb lets a NaN wetness through; the project id is compared unsigned.

## Harness notes

- The wait loops end in the tests because the sleep stub writes 0 into the running script's flags word:
  `out=0x000F0405:0@0x409F7DD0:0` (argument 0x8234 + offset = 0x40A00004), the trick of NoisePilot3's
  Thread.cpp. `_strrchr` is transparent (runs on the poked names, with and without a backslash).
- Mutants that fail: NaN-rejecting wetness test, priority bound, the segment decrement, "fixing" the
  StopMixMan message, a signed project test, polling the loaded script, the inverted loaded flag, passing
  the whole program id.
