# Port: files, saves and system queries (port/host/files)

The XAPI file functions, the CRT's file streams, the save-game functions with
their content signatures, and the remaining XAPI system queries, for the Mac
port. Written 2026-11-01.

## Files

| File | Contents |
|---|---|
| `port/host/files/files.h` | drive mapping, `PonPath`, `PonFile`, Win32 error codes, helpers other modules may use (`pon_files_disc_path`) |
| `port/host/files/paths.c` | guest path parsing and normalisation, host paths (case-insensitive), wildcards, the once-per-path open log |
| `port/host/files/xfile.c` | `CreateFileA`, `ReadFile`, `WriteFile`, `SetFilePointer`, `GetFileSize`, `SetEndOfFile`, `FindFirstFileA`, `GetDiskFreeSpaceExA`; the `CloseHandle` closers for `PON_H_FILE`/`PON_H_FIND` (registered from a constructor) |
| `port/host/files/stdio.c` | `fopen`, `fread`, `fwrite`, `fseek`, `ftell`, `fclose`, `fflush` |
| `port/host/files/savegame.c` | `XCreateSaveGame`, `XDeleteSaveGame`, `XFindFirstSaveGame`, `XFindNextSaveGame`, `XFindClose`, `XCalculateSignatureBegin/Update/End` |
| `port/host/files/sha1.c` | SHA-1 and HMAC-SHA1 |
| `port/host/files/system.c` | `XGetVideoStandard`, `XGetVideoFlags`, `XGetAudioFlags`, `XGetLanguage`, `XGetGameRegion`, `GetLocalTime_0017C77C`, `GetSystemTime`, `XLaunchNewImageA` |

## Drives and paths

| Guest | Mac |
|---|---|
| `D:\`, `d:\`, `\Device\Cdrom0\`, `\??\D:\`, names without a drive | the disc image (read-only, `port/host/iso.h`) |
| `T:\` | `~/Library/Application Support/PathOfNeo/T` |
| `U:\` | `.../PathOfNeo/U` (save games) |
| `Z:\` | `.../PathOfNeo/Z` (the utility drive) |

Other drives and device paths fail with `ERROR_PATH_NOT_FOUND` (logged once).
Separators `/` and `\` both work, repeats collapse, `.` and `..` are resolved
(never above the drive root), names are case-insensitive on the disc and on
the host folders (a case-insensitive directory scan backs up `lstat` on
case-sensitive volumes).

Path forms found in the game (src/ and the XBE's strings): `"D:\Resources.xpr"`
(XBMain, through `fopen`), `"D:\common\Louie\%s"`, `"D:\Shaders\..."`
(MG_Display), `"d:\Movies"` (SG_MoviePlayer, CRI), `"d:/sound/..."`
(NoisePilot3, which turns `/` into `\`), relative names that the game prefixes
with `"D:\"` itself (XBFile_FullPath, sfFile_Xbox::Open), `"U:\"` (saves),
`"Z:\NS..WAD"` (NoisePilot3 looks for the global sample WAD in the utility
region first; it is absent, so the disc copy is used). `\Device\Cdrom0`,
`\Device\Harddisk0\...` and `t:\$u\` are strings of XAPI itself, not used by
game code. The CRT's `fopen` takes names as given; a relative name there is
taken relative to `D:\` (the title's directory).

## Behaviour (from the XDK 5849 code in the XBE)

- `CreateFileA` (0x0017C92D): dispositions 1-5 (5 needs `GENERIC_WRITE`,
  else `ERROR_INVALID_PARAMETER`); `CREATE_NEW` on an existing file:
  `ERROR_FILE_EXISTS`; a directory without `FILE_FLAG_BACKUP_SEMANTICS`:
  `ERROR_PATH_NOT_FOUND` if the name ends in `\`, else `ERROR_ACCESS_DENIED`;
  success sets `ERROR_ALREADY_EXISTS` (`CREATE_ALWAYS`/`OPEN_ALWAYS` on an
  existing file) or 0. Missing file: `ERROR_FILE_NOT_FOUND`; missing directory
  on the way: `ERROR_PATH_NOT_FOUND` (CDiskManFile::open gives up at once on
  these and retries for ever on anything else, so they matter). Write access or
  a creating disposition on the disc: `ERROR_ACCESS_DENIED`.
- `ReadFile` (0x0017CAB8): synchronous (the game never passes an OVERLAPPED;
  one would be logged and done synchronously); at or past the end it succeeds
  with 0 bytes. Every read loop in the game retries for ever on failure. A short
  read from the image reports `ERROR_CRC` (the disk manager's "dirty disc").
- `SetFilePointer` (0x0017CCFF): methods 0 begin, 2 end, anything else current;
  negative result: `ERROR_NEGATIVE_SEEK`; >= 4 GB without a high word:
  `ERROR_INVALID_PARAMETER`; a low word of 0xFFFFFFFF clears the error.
- `GetFileSize` (0x0017CF26): a size of 0xFFFFFFFF clears the error.
- `FindFirstFileA`: wildcards in the last component; the matches are
  collected at once; the handle is closed with `CloseHandle` (as
  FileExists_SanityCheck does). `WIN32_FIND_DATAA` is the Xbox layout (0x140
  bytes, `cFileName` at +0x2C). `FindNextFileA`/`FindClose` are not imported.
- `GetDiskFreeSpaceExA`: the Mac's free space, capped at 4 GB.
- Streams: a `FILE*` is a `PON_H_FILE` handle (the game never looks inside a
  FILE); unbuffered; a failed `fopen` leaves `CreateFileA`'s error (XBResource
  reads it). Text mode is read as binary (logged once; the game uses "rb"/"wb").

Threads: several game threads do file I/O (XBFile_AsyncThread, NoisePilot3's
CThread). Each open file has its own mutex; reads and writes of 64 KB or more
give the guest lock up while the host does them. Tested with 8 threads doing
random reads up to 1 MB under ThreadSanitizer (no races in the module).

## Save games

Layout and errors follow XAPI (XCreateSaveGame 0x0017D3D4,
XFindFirstSaveGame 0x0017D707, the name hash 0x0017CF9A):

- directory `U:\XXXXXXXXXXXX` = 12 upper-case hex digits of
  `h = (h * 0x10000 + c) mod (2^48 - 59)` over the UTF-16 name, as on the Xbox
  ("PON Settings" -> `843617652081`);
- `SaveMeta.xbx`: UTF-16LE, BOM, `Name=<name>\r\n` (and `NoCopy=1\r\n` with
  flag 1);
- `XCreateSaveGame`: `OPEN_EXISTING` checks the name in SaveMeta
  (`ERROR_PATH_NOT_FOUND` without the directory, 0x491 `ERROR_NO_MATCH` for
  another name); other dispositions create the directory and SaveMeta or accept
  an existing one with the same name (else `ERROR_CANNOT_MAKE`; `CREATE_NEW`:
  `ERROR_ALREADY_EXISTS`); the returned path is `"U:\XXXXXXXXXXXX\"`;
- `XFindFirstSaveGame`/`XFindNextSaveGame`: the root's directories with a
  SaveMeta name, `ERROR_NO_MORE_FILES` at the end; `XGAME_FIND_DATA` (0x344):
  the directory's find data, `szSaveGameDirectory` at +0x140, the name at +0x244.

Signatures: on the Xbox, `XCalculateSignatureEnd` is HMAC-SHA1 over
SHA1(data) with a key derived from the certificate's title signature key and
the kernel's XboxCERTKey (not available to the port). The port keys the HMAC
with the certificate's title signature key itself (XBE certificate +0xC0, read
from the loaded XBE). The game only compares signatures it computed (the
first 20 bytes of each save file against a fresh signature of the rest), so
saves round-trip; saves copied from a real Xbox would be rejected as damaged.
`XCALCSIG_FLAG_NON_ROAMABLE` (flag 1, unused by the game) uses a second key.

## System queries

| Query | Answer | Why |
|---|---|---|
| `XGetVideoStandard` | 3 (PAL-I) | a European console |
| `XGetVideoFlags` | 0x40 (PAL-60); `PON_WIDESCREEN=1` adds 0x01 | see below |
| `XGetAudioFlags` | 0 (stereo) | the Mac's output; no AC-3/DTS |
| `XGetLanguage` | 1 (English); `PON_LANGUAGE=de/fr/es/it` | SetXboxLanguage maps them in region 4 |
| `XGetGameRegion` | 4 (rest of world = Europe) | the certificate's region |
| `GetLocalTime`, `GetSystemTime` | the Mac's local time / UTC | |
| `XLaunchNewImageA` | logs; for the dashboard (NULL) exits the process | the game only calls it from sfMemoryCard_LaunchDashboard (not enough space for saves, which the port never reports) |

Video: with PAL-I and the PAL-60 flag, sgGraphicsDevice_Xbox::Init
(0x0016218C) sets up a 640x480 back buffer at 60 Hz and IsPal50Hz (0x0003FA81)
is false, so the game uses its 60 Hz timing. Alternatives: PAL without PAL-60
runs the game at 50 Hz; the 480p flag only matters for NTSC, where it makes
the front buffer 720x480 (non-square pixels), and NTSC does not match the
European region and disc.

## Checks

- A test harness outside the tree (fake guest memory and handles, the real
  disc image) covers paths (`d:/sound/../Sound//x.wad`, `\Device\Cdrom0\...`,
  `\??\U:\a\.\b\`, `levels\..\..\x`, unknown drives), disc reads, seeks past
  the end, EOF reads, error codes (2, 3, 5, 80, 131, 183), wildcard finds,
  host files (create, `OPEN_ALWAYS` again with 183, truncate), streams, a save
  written and read back like sfMemoryCard_HardDisk (signature matches),
  XFindFirst/NextSaveGame, XDeleteSaveGame, SHA-1/HMAC known answers; clean
  under ASan/UBSan, and 8 threads x 300 random reads (up to 1 MB) compared
  with the image under TSan.
- The game (2026-11-01, with port/libc's string and printf functions): reads
  the 87 shader programs (`D:\Shaders\*.xvu/.xpu`) and
  `D:\common\Louie\baddisk_English(_prompt).tga`, then stops in
  sgGraphicsDevice_Xbox::InitShaders -> suDataSetManager::GetDataSetCreator,
  spinning in ShaderMap::find: the C++ static initializers do not run yet
  ("331 without source yet"), so the map's header node is never built. The
  saves (sfInitialiseMemoryCard_HardDisk), the wad (InitWadFile) and
  `D:\Resources.xpr` (XBRender_Init) come after that in main().

## Open points

- `port/host/iso.c` `pon_iso_list` reads the directory through a pointer into
  `g_dirs` after dropping the lock; `load_dir` can `realloc` `g_dirs` from
  another thread meanwhile (a use-after-free under concurrent first visits of
  directories). `FindFirstFileA` on the disc uses it.
- `port/host/threads.c` `CreateEventA` does not set the last error. XAPI sets
  0 (or `ERROR_ALREADY_EXISTS` for an existing named event, 0x0017BFB4), and
  XBFile_StartAsyncLoad (0x00157536) fails if `GetLastError()` is
  `ERROR_ALREADY_EXISTS` right after `CreateEventA("MATRIX_ASYNC_LOAD")`: a
  stale 183 from an earlier `CreateFileA(OPEN_ALWAYS)` would stop the async
  loader from starting.
