# Louie\LouieHooks.cpp (`0x0013D100`–`0x0013EF93`; file name from the message "Bad hook ID %d sent to LouieHooksGetWeaponStatus")

Source: `src/Louie/LouieHooks.cpp`. 57 functions VALIDATED. Game structures are seen through local views.

## Bounds

- **observed** Starts after LouieFont.cpp's last function (`0x0013D0DA`); its only .rdata is the message
  (`0x002A85E0`). From `0x0013EF94` the code (render object accessors / constructors, then keyframe commands)
  belongs to LouieKeyframe.cpp, whose .rdata starts with the render object vftables (`0x002A8618`).
- **inferred** The file name: "LouieHooksGetWeaponStatus" reads like a function of a LouieHooks module.

## Behaviour

- **observed** Hooks are called by the "Call Hook" dispatcher (`0x00140B07`, LouieKeyframe.cpp area) as
  Hook(hook, file) (some with a third argument: a bool or a slot, the reticle with two floats). They exchange
  values through the file's int variables (LouieFile::GetHookValue with the hook's return variable id) and float
  variables (the reticle: id, id + 1, id + 2).
- **observed** Groups: weapon selection hints and slots (inventory, `0x0030B944..46`), chapter records
  (`0x002F04EC`, 51 x 0x8C) and chapter / level loading by text id, prompts and goals, pause, options (text ids
  of the 17 settings, stepping them up / down, applying them: `0x0013E5AD` sets volumes, language, subtitles,
  rumble, camera reset, controller layout), flags (`0x002F04D8`, `0x002EFCDC`, the player's +0x94), the reticle
  position (`0x0013E241`: projection of the player's aim point, or the aim camera's ray hit) and weapon status.
- **observed** Actor_GetMaxHealth (`0x0013D100`, Overlays.cpp's name) returns the health float for some
  character types and the FightAI's integer for others (0 without an actor).

## Quirks (observed)

- `0x0013DDCA` looks up int variable 4 and ignores it.
- `0x0013E0C1` / `0x0013E8C1`: option 12 shows the difficulty as text only when Louie file 4 exists, else as the
  value 5 / 10 / 15.
- Turning rumble on (option 10) starts a short rumble (motor 4, 5 frames).

## Tests

- Bool results of callees are declared u8 (the original normalises them with `neg/sbb` or `movzx`), and stubs
  return 2 as well; the camera's virtual call uses a real camera vftable (`0x00284C3C`).
