# bin/ — where heavenzip looks for the programs it spawns

A profile names a program by this path (or by a bare name, looked up on `PATH`).
The release workflow populates this directory; this repository also tracks the
Linux copies the test suite exercises, so `ctest` can drive the real engine instead
of skipping.

| file | what it is |
|---|---|
| `ziptastic-<version>-linux-x86_64` | the engine every profile ends with; fetched by `sync-binaries` and recorded in `ENGINE` |
| `7z`, `unarc` | 7-Zip and its unpacker |
| `arc` | FreeArc's archiver (`unarc` restores it) |
| `brotli`, `precomp`, `xz` | bundled compressors, built by `build-tools` |
| `zstd`, `zpaq` | looked up as system tools; these copies are here so the tests can drive them locally |
| `7z-wrap`, `arc-wrap`, `zpaq-wrap` | adapter scripts from `tools/`, MIT like the orchestrator |
| `ENGINE` | tag, asset name, sha256 and fetch time of the engine above |

The binaries are **not** covered by heavenzip's MIT `LICENSE` (see `NOTICE`); each
keeps its own licence. `docs/BUNDLING.md` states the distribution rule and
`docs/TOOL_MANIFEST.md` carries the per-tool table. A release archive ships the
licence and source files each tool requires under `sources/`, assembled by
`.github/workflows/build-tools.yml`. `docs/PERMISSIONS.md` records the tools that
may not be shipped at all — `srep` is the one every profile must treat as optional.

This directory is tracked on purpose rather than left empty: `ci.yml` fetches the
engine into it and then runs `compress` end to end (including `max-deflate`, which
needs `precomp` and `xz`), and `ctest`'s integration tests drive the real binaries
instead of skipping. Removing the files from git would turn those checks into
skips, not into a cleaner repository.

These are build artefacts, not sources. `bin/ziptastic`, `bin/ziptastic.exe`,
`bin/srep`, `bin/paq8px` and `bin/preflate` are ignored by `.gitignore` because a
developer places or builds those locally.
