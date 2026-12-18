# Packaging decision: which binaries a release may carry

The shipped profiles in `config/syc.ini` name more programs than the engine:
`srep`, `paq8px`, `precomp`, `xz`, `zstd`, `gzip`, and the adapters `7z-wrap`,
`arc-wrap` and `zpaq-wrap`. `bin/` in this repository is the release bundle's
Linux staging directory — ziptastic from `sync-binaries` plus the other programs
the build workflow produces, listed in `bin/README.md` — so the tracked tree
carries more than the engine alone. `srep` and `paq8px` are not in `bin/` and
are optional steps, so their profiles still run. `gzip` and the `zstd` profile
use bare names looked up on `PATH`. This document is the decision that has been
outstanding since phase 5, written down so it is not re-litigated in a chat.

Two things are being decided, and they are not the same thing:

- **may it run** — always yes for a binary the user supplies themselves;
- **may it ship** — whether this repository's release archive may contain it.

`TOOL_MANIFEST.md` and `BUNDLING.md` disagree about the second. This file settles
it and says which document now governs.

## The rule

heavenzip is an aggregator, not a linker: it spawns separate programs and passes
files between them. Under that model a release **may** include a third-party
program in its own directory, keeping its own licence, while the orchestrator
stays MIT. `BUNDLING.md` describes this correctly and is the governing document;
`TOOL_MANIFEST.md`'s single `redistribute?` column conflates "may run" with "may
ship", and marks every GPL tool `no` on that basis. That column is the error.

Three groups still cannot ship, and they are the ones that matter here:

| group | why it cannot ship | example |
|---|---|---|
| **no licence at all** | no licence means all rights reserved; there is no permission to redistribute, only to read | `srep`, `crush`, `CCM`, `DeflOpt` |
| **commercial / closed** | the licence forbids redistribution | `nanozip`, `WinRK`, `Document Press` |
| **copyleft we cannot accompany** | a GPL binary may ship only with its licence text and a way to obtain its source, and only as a separate program | `paq8px`, `upx`, `ECM` |

> Not legal advice. The aggregation reading is the ordinary one — it is why a
> Linux distribution ships MIT, GPL and Apache software on one medium — but a
> commercial release should have it reviewed. `LICENSING_DECISION.md` covers the
> separate question of whether *our* licences should change; the answer there is
> no, and nothing in this document revisits it.

## Per-tool verdict

| tool | licence | may run | may ship | verdict |
|---|---|---|---|---|
| **ziptastic** | MIT (this fleet) | yes | yes | already shipped by `sync-binaries`; the engine every profile ends with |
| **preflate** | Apache-2.0 | yes | **yes** | the cheapest to ship: permissive, needs only its `LICENSE` and a provenance note. No prebuilt release exists upstream, so shipping means building it per platform — a build-and-publish job, not a licence question |
| **paq8px** | GPL-2.0 | yes | **yes, as a separate program** | may go in `tools/paq8px/` with the GPL text and a source offer. Never inside ziptastic. A large CM compressor; ship only if a release binary is worth maintaining |
| **srep** | **Bulat Ziganshin's, all rights reserved** | yes, if the user supplies it | **no** | `old/srep-main/…/srep.cpp` says "Copyright (C) 2009-2014 Bulat Ziganshin. All rights reserved." with no licence file. It is his private project; the licence is his to grant and **we do not hold it**. The bundle ships it with source and this notice; that inclusion is a publisher's decision, recorded here rather than assumed. `HCS/LICENSES/sources/srep-HEADER.txt` is the evidence; the outreach tracked in `docs/PERMISSIONS.md` is the only path to changing this |
| **ECT** | Apache-2.0 | yes | yes | already marked `YES` in `TOOL_MANIFEST.md`, and the one row that column got right |

The practical consequence, as `build-tools.yml` assembles it today: the bundle
carries the engine and the programs that workflow builds — `xz`, `precomp`,
`7z`/`unarc`, FreeArc's `arc`, `brotli`, `paq8px` and the adapters `7z-wrap`,
`arc-wrap` and `zpaq-wrap` — each in `bin/` with its own licence and provenance
(see `NOTICE`). `srep` is the row where the table and the
bundle differ: the workflow builds it and ships it with its source and this notice,
and that inclusion is a publisher's decision rather than a licence position.
Because there is no permission, no profile may *depend* on it — every srep step is
`optional`, so a bundle without it still runs, and a machine where the user supplied
it gets the extra pass. `preflate` is not built here at all; `media` routes to the
engine, which links it. The `zstd` profile and the `gzip` profile name tools on
`PATH`; the `zpaq` profile resolves `bin/zpaq-wrap`, which looks for zpaq on `PATH`
or beside itself.

## What a profile does when its binary is absent

The code already does the right thing and the behaviour is contractual, not
incidental — `src/main.cpp` resolves every program before the first step runs:

```
heavenzip: step `xz` needs `bin/xz.exe`, which is not on PATH and does not exist.
Nothing was run and the input is untouched. Place the binary in bin/, or run the
workflow that provides it (sync-binaries for the engine, build-tools for the rest).
```

That is a refusal with exit 1, before any intermediate file is rewritten. An
`optional` step is the declared exception: it is dropped with a `note` line and the
rest of the chain runs — which is what lets `text` compress on a machine without
srep. What the required case must never become is a warning followed by a run that
quietly skipped the step: that would report success for a pipeline that did not do
what the profile says. `validate` warns by default and fails under `--require-bins`,
which is the right split — a fresh clone has no binaries, and a release check does.

## Why preflate is still not built, specifically

`preflate` was attempted on 15 Nov 2026 and fails for a reason that is not "nobody
got round to it". Recorded here so the next session starts from the facts.

**preflate does not build on POSIX at all.** `support/filestream.cpp` calls
`_ftelli64` and `_fseeki64` unconditionally — MSVC-only names with no `#ifdef`.
Compiling it with clang gives:

```
support/filestream.cpp:34:10: error: use of undeclared identifier '_ftelli64'
support/filestream.cpp:38:3: error: use of undeclared identifier '_fseeki64'
```

The fix is a two-line patch (`ftello`/`fseeko`), and the fleet's rule is that
vendored source is not patched — so this needs either an upstream patch or a
deliberate decision to carry one. It is also why `media` has never run: the
profile names `preflate` with `--in-place`, which is not preflate's CLI either
(its options are `-s` to split, `-r`/`-x` to recombine, producing **two** files
rather than the one-in-one-out a heavenzip step expects). Even a built preflate
needs an adapter before that profile can work.

**paq8px builds with g++ but not with the zig toolchain.** Its `CMakeLists.txt`
passes GCC-only flags:

```
error: unknown clang option: "-floop-strip-mine"
```

That CI job now exists and is why the bundle carries paq8px: the `paq8px` job in
`.github/workflows/build-tools.yml` builds it with the container's `g++`, checks the
binary's glibc floor against the build image, round-trips a random file, and packages
it with its GPL text and source for attachment to a release. Zig locally still
cannot build it, which is why the job uses `g++` rather than the fleet's usual
cross-compiler.

Net effect: `plain` is the pipeline every install can run, because it needs only the
engine; the others work where their tool is present — bundled by `build-tools`, or on
`PATH` for `gzip` and the `zstd` profile. The `zpaq` profile uses `bin/zpaq-wrap`,
which looks on `PATH` or beside itself.

### The CPU baseline, which CI cannot check

The first published bundle crashed with `Illegal instruction` on `heavenzip validate`.
zig builds for the machine doing the building unless it is told otherwise, so the
binary used instructions the target CPU lacks — and the CI round trip passed, because
it ran on the same class of machine that produced it.

Both zig invocations now pass `-target x86_64-linux-gnu.2.28`, which pins the glibc
floor *and* a baseline CPU. `paq8px` is built with gcc's `-march=nocona`, already a
2004-era baseline, and `srep` is cross-compiled the same way as heavenzip.

### brotli is bundled statically

Built from the vault with `BUILD_SHARED_LIBS=OFF`. The default build links five of
brotli's own shared objects, which a self-contained bundle cannot carry; statically it
needs only libc and libm. Its CLI is `-o OUT IN`; no shipped profile names brotli, so
the bundle carries the binary without a route to it.

### Every path is relative to the install, not to the caller

The profiles say `bin/ziptastic.exe` and a manifest records `bin/ziptastic`, and
both are relative to the bundle, not to the directory the user is standing in. The
CLI therefore registers the install roots at startup — the executable's directory,
its parent (the repository root above `build/`), and the parent of `--config` — and
resolves a relative program against them when it is not in the current directory.
The manifest keeps the relative name, so a package made on one machine restores on
another where the install lives elsewhere, and the runner anchors the name to a real
path only at the moment it spawns it. Config discovery uses the executable's real
path (`/proc/self/exe` on Linux), so `PATH=/opt/heavenzip:$PATH heavenzip compress
notes.txt` finds `config/` beside the binary. The same rule applies to a payload:
`decompress` uses the archive the caller named, not the name recorded at
compression time, so a `.hzpkg`/`.hzpipeline` pair that was moved or renamed
restores where it now lives. An archive written before the manifest was named
after the payload (an older build wrote `a.txt.hzpipeline` for `--out b.hzpkg`)
still restores: the payload's directory is searched for the manifest that records
it. That fallback is the one place a manifest is found by something other than
its own name, and it refuses to guess when two manifests claim the same payload.
It matches the payload name the manifest recorded, and when the payload was
renamed as well — leaving no manifest that names the file the caller asked for —
a single manifest whose recorded payload is gone is accepted as the only record
left, while two or more such orphans are refused rather than guessed between.
Those tiers, and the refusal at each, are pinned by `unit.manifest-lookup`, which
writes real manifests into a temporary directory and calls the lookup directly. `integration.installed-usage` stages
that layout and runs both directions from unrelated directories, one through `PATH`;
before this, both only worked from the bundle root, which is why CI's `cd` into the
extracted directory hid it.

### zstd and zpaq are looked up, not bundled

The `zstd` profile names `zstd`, and `zpaq` goes through `bin/zpaq-wrap`; both are
PATH tools, so the bundle carries neither binary. It does carry the wrapper, because
`zpaq-wrap` is what the profile resolves and without it the step refused before ever
looking for zpaq. The wrapper looks for the binary in three places now — `ZPAQ_BIN`,
the copy beside itself, then PATH — so a machine with a normal zpaq install works and
the tracked `bin/zpaq` still serves the tests.

### The media profile routes to the engine, not to a preflate binary

`ziptastic` links preflate — its `docs/LICENCES.md` says so: "the DEFLATE recompression".
Media files carry DEFLATE streams inside containers (PNG, JPEG, PDF, ZIP), and the
engine recompresses them itself.

The `media` profile once routed through a standalone `preflate` binary instead. That was
wrong: `preflate -s` takes a *raw* deflate stream and fails on a PNG. The standalone
binary still ships for Windows, because a raw stream is a legitimate thing to hand it,
but no profile depends on it.

### The bundle's glibc floor is 2.35

The bundle is assembled in an `ubuntu:22.04` container, and that is what sets the
floor: the engine requires `GLIBC_2.34`, so a 20.04 (2.31) build image cannot even
execute the thing it is packaging — the assembly step's own round trip failed with
`version 'GLIBC_2.34' not found`. paq8px built against 22.04 needs 2.35, so that is
the bundle's number. `heavenzip` and `srep` are cross-compiled with zig against 2.28
and are not the constraint.

### The glibc floor, learned the hard way again

The first `build-tools` run built paq8px on `ubuntu-latest` and produced a binary
that demands **`GLIBC_2.38` and `GLIBC_2.43`** — it would not start on Debian 12
(2.36), which is the same defect ziptastic 1.4.2 shipped with before its floor was
fixed. The build now runs inside an `ubuntu:20.04` container, so the floor is the
container's glibc rather than the runner's, and a step reads the binary's own
symbol versions with `objdump -T` and fails if any is newer than the build image.
A binary that builds but cannot start is worse than no binary: it passes every
check that does not try to run it.

## Two follow-ups this decision created (both now done)

1. **`TOOL_MANIFEST.md`'s `redistribute?` column** became two columns, `may run`
   and `may ship`, and its GPL rows were re-marked under the aggregation rule
   above. **Done** in `docs/TOOL_MANIFEST.md`.
2. **Binary names are Windows-shaped.** The profiles say `bin/srep.exe` and
   `bin/ziptastic.exe`, and the shipped Linux binary is
   `bin/ziptastic-1.5.0-linux-x86_64`. **Done**: `resolve_program` strips/adds
   `.exe` for the platform, and when the unversioned engine is absent it reads
   `bin/ENGINE`'s `asset` line (then a `ziptastic-*` listing) so the shipped
   config reaches the versioned Linux binary. `integration.shipped-config` runs
   `compress` and `decompress` against `config/` for real, so a dry-run can no
   longer hide this.

## What this does not change

No code, no profile, no `bin/` content. The release carries the engine and the
bundled programs listed above, each under its own licence.
This file exists so the next session does not have to work out the same answer
from three documents that disagreed.
