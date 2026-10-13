# CGameRimExeTrigger file (`0x0012A0F5`–`0x0012B5F1`)

Source: `src/unknown/gameRimExeTrigger.cpp`, `src/unknown/gameRimExeTrigger.h` (file name a hypothesis after
gameRimExeAI.cpp; directory probably `Matrix\Shared\RIM`). 30 functions, all VALIDATED: the constructor, the
volume test `Rim_IsActorInTrigger`, 27 command handlers and `RegisterFunctions`.

## Bounds

- **observed** Code from the constructor `0x0012A0F5` ("TRIGGER", right after CGameRimExeSpacewarp's
  RegisterFunctions `0x0012A0D4`) to CGameRimExeTrigger::RegisterFunctions (`0x0012B457`-`0x0012B5F1`, RTTI
  vftable slot 5). `0x0012B5F2` (the RIM log) starts the RIM execution core (findings/RimExecute.md).
- **observed** `.rdata`: the three float constants every CGameRimExe* file starts with (`0x002A6B0C`), the
  vftable `0x002A6B1C`, "TRIGGER" and the handlers' messages up to `0x002A729F`; the RIM log's strings follow
  without the float constants (the core file does not include that header).
- **observed** All 30 functions are in the REA inventory; no code gaps.

## Class and handlers

- **observed** `CGameRimExeTrigger` = `CRimExecuteClass("TRIGGER")` with 0x20 handler slots; slot 5 makes 29
  SetFunction calls (ids 1-0x1F except 5 and 0x1A; 0x0B and 0x0E get the shared `return true` 0x000A8D8C).
  Created as "RimExeTrigger" (GamePointers +0x43C).
- **observed** Most handlers act on the script's trigger (`RimContext::actorHandle` is the trigger's handle)
  or on triggers named by parameters, through `Rim_FindTrigger` (gameRimExeAI.cpp).
- **observed** Trigger fields (view `RimTrigVolume`): name at +0, four script values at +0x20 (Set/Get/
  IncrementTriggerValue index them without a bounds check), flags +0x30, centre +0x38 (the plane normal of a
  one-way plane, with its d at +0x44), facing direction +0x48, radius +0x54, planes +0x5C, +0x60 tested with
  flag 0x20 (linked to the background object at *+0x84).
- **observed** Flags: low nibble = shape (1 sphere, 2 box of six planes, 4 one-way plane bounded by four
  edge planes); 0x10 widen by the actor's radius (else the actor must fit inside); 0x200 off ("IsTriggerOn",
  MakeActive, ToggleTrigger); 0x800 two-sided (facing either way, plane crossing back counts);
  0x1C000 facing test (actor axis m[2]/m[6]/m[10] against the direction, >= 0.9) unless 0x100;
  0x2000000 "_TRIGrimflagged"; 0x4000000 streamer flag; 0x8000000 touched (command 0x1F).
- **observed** `Rim_IsActorInTrigger` (`0x0012A113`, cdecl, also RIM AI command 0x9F): a one-way plane counts
  when the actor's position (+0xF0) is in front and its previous position (+0x108) behind (or the reverse with
  0x800), within the edge planes; the actor's radius is +0x1AC (gameRimExeRim.h's "reach").
- **observed** Box extents (commands 0x12, 0x18) come from opposite planes' d: x = |d4 + d2|, y = |d1 + d0|,
  z = |d5 + d3| (summed in x87 double precision before fabs).
- **observed** InstantExplosion (0x19) supports only sphere triggers and kind 13 (detpack): the grenade
  record params[1] (GrenadeStats6.bin, 0x90 bytes) gives the impulses, a shake and ten particle effects
  (spawned through the platform slot `0x002EF3E0` while debugsettings +0x2DC is set); the sound is
  `table[0x6B2]`, or `[0x6B4]` while the player's AI has focus flag 0x100 (+0x5D4).
- **inferred** The viewport effects object (+0x4BC) has a shake at +0x94, the 3D ripple at +0xBC (command
  0x12; RIM GLOBAL's Ripple3DBRPAxis uses the same call) and the heat haze masks at +0xC4 (0x13 add, 0x17
  remove).

## Original quirks (reproduced)

- Commands 0x11 and 0x12 log GetActorsInTrigger's message, 0x17 HeatHazeMask's; OpenDoor only warns and
  succeeds, WeatherSystemTrigger warns and fails; 0x0D's NaN radius / plane distance never counts as inside.
- GetActorsInTrigger's character-type test compares `type & 0xFF` with a value that must have bits 16-23 set:
  that alternative can never match (dead logic); only the full comparison works.

## Harness notes

- **limitation** Arguments that point to the caller's stack (the impulse / anti-gravity / ripple / particle
  positions, HurtAllInTrigger's amount, the sound handle) are relaxed as frame pointers: their contents are not
  compared. The calls of `0x0008CBAB` built with `sub esp` (ActorImpulse, InstantExplosion) compare only the
  first words. Both were re-checked with a scratch wrapper around the harness that digests the pointed-to
  bytes and compares all 14 words of `0x0008CBAB` (`deepcheck.py`, scratch only): all pass, and mutants
  (swapped position components, `&trigger->pos` for the local copy, the hurt amount, flag order) fail there.
- Float summation orders of `Rim_IsActorInTrigger` (sphere distance, box planes) were checked with focused
  scratch specs (b - a = (4096, 1, 1.5) sums to 2^24 + 4 in the original order and 2^24 + 2 otherwise):
  the original order passes, the swapped one fails. The recorded spec of 0x0D includes such an input.
- Mutants that fail: facing `>=`, sphere `>=`, plane crossing `>=`, squad `> 0`, the group loop, TriggerTouched
  flag. Equivalent survivors: `-r` for `0.0f - r` (only compared), the float sum inside fabs (exact in
  double), `>=` in the ripple's size selection (equal sizes), the dead `& 0xFF` comparison.
