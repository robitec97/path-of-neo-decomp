# Setup

Installed on 2026-10-12, macOS 26.6.2 on Apple Silicon (arm64).

Analysis tools live in `~/tools`, not in this folder: `~/Desktop` is
iCloud-synced and iCloud can evict files to dataless placeholders.

| Component | Version | Location | Notes |
|---|---|---|---|
| REA (`rea-agents`) | 6.4.0 | `npm install --global rea-agents@6.4.0` → `/opt/homebrew/bin/rea` | registered for Claude Code with `rea setup --client claude_code` |
| Node.js | 26.7.0 | Homebrew | REA needs 22.19+, 24.11+ or 26+ |
| JDK | OpenJDK 21.0.12.1 | `/opt/homebrew/opt/openjdk@21` (keg-only) | Ghidra 12.1 requires JDK 21+ |
| Ghidra | 12.1.4 (`ghidra_12.1.4_PUBLIC_20260921.zip`, SHA-256 `ddac49f903da9d5bac833e5cc79395098b9c33cfd3279be5f31bd00387d2d4db`, matches the GitHub release digest) | `~/tools/ghidra_12.1.4_PUBLIC` | the version REA verifies against |
| ghidra-xbe | build-202610100001 for Ghidra 12.1.4 (SHA-256 `038df3c7c23fc8e17f679723e74a3a4dfafbf12ea85e8a7f4dfbce95dbb26320`, matches the release digest) | `Ghidra/Extensions/ghidra-xbe` | XBE loader for direct Ghidra use; also the source of `config/xboxkrnl_exports.tsv` |

## Ghidra natives on Apple Silicon

The official zip ships no `mac_arm_64` decompiler. Build it from the bundled
sources (one goal per `make` call; the Makefile defaults to x86_64 on Darwin):

```sh
cd ~/tools/ghidra_12.1.4_PUBLIC/Ghidra/Features/Decompiler/src/decompile/cpp
make -j10 ghidra_opt ARCH_TYPE="-arch arm64" ADDITIONAL_FLAGS="-mmacosx-version-min=11.0 -w"
make -j10 sleigh_opt ARCH_TYPE="-arch arm64" ADDITIONAL_FLAGS="-mmacosx-version-min=11.0 -w"
mkdir -p ../../../os/mac_arm_64
cp ghidra_opt ../../../os/mac_arm_64/decompile
cp sleigh_opt ../../../os/mac_arm_64/sleigh
```

The ghidra-xbe `XbSymbolDatabaseCLI` helper is x86_64-only and runs under
Rosetta 2.

## REA registration

`rea setup --client claude_code --yes` added an `rea` MCP server to
`~/.claude.json` (backup: `~/.claude.json.rea.backup`) with
`GHIDRA_INSTALL_DIR` and `JAVA_HOME`, and installed the
`reverse-engineer-anything` skill in `~/.claude/skills/`. Claude Code must be
restarted before the MCP tools appear. Check health with:

```sh
GHIDRA_INSTALL_DIR=~/tools/ghidra_12.1.4_PUBLIC JAVA_HOME=/opt/homebrew/opt/openjdk@21 \
  rea doctor --provider ghidra --client claude_code --skill --json
```

Large targets need a longer Ghidra startup deadline than the 330 s default:
`REA_GHIDRA_STARTUP_TIMEOUT_MS=1800000`.

## Known issues

- `rea setup` stored the versioned Cellar path
  `/opt/homebrew/Cellar/openjdk@21/21.0.12.1/...` as `JAVA_HOME` in
  `~/.claude.json`. After `brew upgrade openjdk@21` that path disappears; re-run
  `rea setup --client claude_code` (or point it at
  `/opt/homebrew/opt/openjdk@21/libexec/openjdk.jdk/Contents/Home`).
- REA 6.4.0 has no "create function" tool and refuses XBE input; both are
  worked around by the PE wrapper (`tools/xbe2pe.py`, `--exports`).
- An MCP response larger than the stdio budget (e.g. `list_names` on this
  binary) fails with `resource_constraint`; use `export_evidence_bundle` or
  narrower queries.

## Git

The project is a git repository (private GitHub remote). Its git directory is
kept outside the iCloud-synced Desktop, at `~/tools/git/matrix-decompile-v2.git`
(the project's `.git` is a file pointing there), so iCloud cannot evict or
duplicate repository internals. `gh` does not follow that pointer; use plain
`git` for remotes and pushes. Game data (the disc image, `extracted/`) and
build objects are ignored (`.gitignore`).
