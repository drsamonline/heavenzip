# External tool manifest

heavenzip is a router: it spawns processes and never links a compressor. That makes
it licence-safe in a way ziptastic cannot be — but only for **tools the user
supplies**.

This file records, for every candidate binary collected so far, what stage it would
serve, its licence, and whether it may be **redistributed** (shipped in a release,
put in a zip, shared with someone else) as opposed to merely **run locally**.

## The rule this repo already states

`PROJECT_OVERVIEW.md` says: *"Do not commit `build/`, `workspace/`, `*.exe`, `*.o`,
or any build artefact."* Applied literally that leaves `bin/` empty. Two workflows
make a deliberate, narrower exception: `sync-binaries` fetches the engine, verifies
it against the release's `SHA256SUMS` and commits it with `bin/ENGINE`, so a clone
and CI have a real engine; `build-tools` stages the other Linux binaries for the
release build. The repository therefore tracks them (`bin/README.md` lists them),
and `ci.yml` runs `max-deflate` through `precomp` and `xz`, so removing them would
break the build rather than tidy it. They are binaries, not sources: each keeps the
licence below, and a release's `sources/` carries the licence texts and sources
that licence requires.

**Redistribution is a different question from execution.** Spawning a GPL binary is
fine. *Shipping* it in an MIT repo's release is not — that is the distinction the
rest of this file turns on.

## Candidates

Two questions, two columns. **may run** asks whether heavenzip may spawn it on a
machine where the user has it; that is a process boundary, so the answer is
always yes. **may ship** asks whether this repository's release archive may
*contain* it, and that is decided per licence under the aggregation rule in
`BUNDLING.md`: a separate program, in its own directory, with its own licence and
a way to obtain its source.

| tool | stage it would serve | licence | may run | may ship |
|---|---|---|---|---|
| **ziptastic** | the engine every profile ends with | MIT (this fleet) | yes | **yes** — already shipped by `sync-binaries` |
| **ECT** (`ect.exe`, `ECT`, mac build) | DEFLATE re-encode for ZIP/PDF/PNG | **Apache-2.0** | yes | **yes** |
| **preflate** | Deflate re-compression | **Apache-2.0** | yes | **yes** — needs a build, not a permission |
| **paq8px** | strong CM backend | **GPL-2+** | yes | **yes, with its source** — never inside ziptastic |
| ECM / UNECM | CD-image ECC strip/restore | GPL | yes | yes, with source |
| ECM3 | CD-image ECC strip/restore | AGPL-3 | yes | yes, with source |
| Radyx 0.92 | GUI frontend | GPL-3 | yes | yes, with source (if wanted) |
| ProcProfile | Windows process profiler | GPL-3 | yes | yes, with source (if wanted) |
| nanozip (`nz.exe`) | strong CM backend | closed source | yes | **no** — needs the author's permission |
| Document Press 6.01 | commercial text compressor | commercial | yes | **no** |
| WinRK 3.12 | commercial archiver | commercial | yes | **no** |
| DeflOpt | removes redundant DEFLATE blocks | none stated | yes | **no** — all rights reserved |
| CCM 1.20a | CM backend | none stated | yes | **no** — all rights reserved |
| crush / miniCRUSH | fast CM backend | none stated | yes | **no** — all rights reserved |
| lzari | educational LZ+arith | none stated | yes | **no** — all rights reserved |
| ashford | CM backend (source included) | none stated | yes | **no** — all rights reserved |
| WABBIE | benchmark GUI | none stated | yes | **no** — all rights reserved |
| SplitSat | file splitter | none stated | yes | **no** — all rights reserved |
| NexoPacker | SFX creator (raw Deflate) | none stated | yes | **no** — all rights reserved |
| `decomp.exe` | 4 KB LZMA decoder | none stated | yes | **no** — all rights reserved |
| MakeLX | EXE header modifier | none stated | yes | **no** — all rights reserved |
| `uFNV.pas` | FNV hash unit (source) | none stated | n/a — a unit, not a program | **no** — all rights reserved |
| **SREP** | huge-dictionary LZ77 preprocessor | **none — all rights reserved** | yes, if the user supplies it | **no, in any form** |

This table replaces two that disagreed. The earlier one had a single
`redistribute?` column that answered "no" for every GPL tool, and a second table
below it answered "yes, with source" for the same tools. One question was being
asked twice with different answers, which is worse than not asking it.

## The shipped profiles and what they need

`config/syc.ini` lists 18 profiles. The programs they name:

- **ziptastic** — `plain`, `text`, `media`, `bmp`. The engine, in `bin/`.
- **srep** — `text`, `max-ratio`, `max-deflate`, `max-ratio-7z`, `freearc-9b`,
  `fa-p`, `fa-precomp-srep-zstd`. Not in `bin/`; every step that names it is
  `optional`, so the chain still runs without it. All rights reserved, no licence
  file: there is no permission to redistribute it. The release workflow builds it
  and ships it with its source and notice, which `docs/PACKAGING.md` records as a
  publisher's decision, not a licence position. No profile may depend on it.
  `HCS/LICENSES/sources/srep-HEADER.txt` is the evidence.
- **paq8px** — `strong`, `max-ratio`. Not in `bin/`; both steps are `optional`.
  GPL-2+. It may ship as a separate program with its licence text and source, in
  `tools/paq8px/`. It may not be linked into ziptastic, which is the line
  `ziptastic`'s plugin ABI exists to hold.
- **precomp** — `max-deflate`, `max-ratio-7z`, `fa-p`, `fa-precomp-srep-zstd`.
  In `bin/`; Apache-2.0.
- **xz** — `max-deflate`, `freearc-9b`, `fa-p`, `audio`, `xz`. In `bin/`; 0BSD.
- **zstd** — `fa-precomp-srep-zstd` uses `bin/zstd.exe`; the `zstd` profile uses
  `zstd` on `PATH`.
- **gzip** — the `gzip` profile uses `gzip` on `PATH`.
- **7z-wrap** — `sevenzip`, `max-ratio-7z`. In `bin/`; MIT adapter around
  `7z`/`unarc` (LGPL-2.1 with the unRAR restriction).
- **arc-wrap** — `freearc`. In `bin/`; MIT adapter around FreeArc's `arc`/`unarc`
  (GPL-2.0).
- **zpaq-wrap** — `zpaq`. In `bin/`; MIT adapter that finds zpaq on `PATH` or
  beside itself.
- **preflate** — no profile names it. `media` routes to the engine, which links
  preflate itself. Apache-2.0.

An earlier version of this file said redistributing paq8px "inside an MIT
project's release would make that release GPL". That is the rule for *linking*,
not for aggregating, and it contradicted `BUNDLING.md` on the next page.
`docs/PACKAGING.md` records the corrected decision.

## What is worth adding to the profiles

1. **ECT as a stage for archives containing DEFLATE.** Apache-2.0, so it can ship.
   It is not in `bin/` yet. `precomp` (Apache-2.0) and `xz` (0BSD), already in
   `bin/`, can ship for the same reason.
2. **A `cd-image` profile (not shipped)** — no such profile is in `config/syc.ini`,
   and no ECM or ECM3 binary is in `bin/`. ECM strips ~12% of every 2352-byte CD
   sector as computable ECC before compression. GPL, so the user must supply it;
   the technique is ECMA-130 and ziptastic can implement it natively later, at
   which point the profile stops needing an external binary at all.
3. **CCM / nanozip as CM alternatives** to paq8px in `max-ratio`, for users who
   cannot or will not run a GPL tool. Both are user-supplied.

## Why this matters for the four-repo architecture

ziptastic must link everything it uses, so its licence ceiling is "permissive
only" — that is why the plugin ABI exists. heavenzip spawns processes, so its
ceiling is much higher, and it is where every copyleft tool on the shelf actually
becomes usable. **The two repos are complementary precisely because of that
difference**, and this manifest is the boundary: what ziptastic may link, heavenzip
may spawn, and neither may ship what neither may redistribute.
