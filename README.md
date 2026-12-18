# heavenzip

<!-- visual:start -->
<p align="center">
  <img src="assets/readme/card.svg" alt="heavenzip: The CHCE orchestrator - chains prebuilt compression binaries into one pipeline." width="100%">
</p>
<!-- visual:end -->

![Screenshot](docs/shot.png)
<p>
  <img alt="live: online" src="docs/assets/badge-live.svg">
  <img alt="build: phase 0" src="docs/assets/badge-build.svg">
  <img alt="tests: none yet" src="docs/assets/badge-tests.svg">
  <img alt="licence: MIT" src="docs/assets/badge-licence.svg">
  <img alt="offline: no network" src="docs/assets/badge-offline.svg">
  <img alt="deps: 0 runtime" src="docs/assets/badge-deps.svg">
</p>

CHCE orchestrator - chains prebuilt binaries

> **Status: phase 7 done — the plan's phases are complete.** CLI, INI parser,
> detector, planner, dispatcher, manifest, external-process tier, bench harness and
> the two reference documents. 13 ctest suites in CI, including a round trip through
> the real ziptastic release binary, an end-to-end run of the shipped `config/`
> against that engine, an installed-layout run from an unrelated directory and
> through `PATH`, an archive from an older build whose manifest is named after its
> input, and a test that the worked example in `docs/PROFILES.md` actually works.
>
> Classification is by content, never extension: magic bytes for media and
> archives, then a printable-ratio test that accepts valid UTF-8, so prose in
> Devanagari is text and a ZIP renamed to `.txt` is still an archive. The read is
> bounded at 64 KiB.
>
> `compress` writes `<input>.hzpkg` and `<input>.hzpipeline`; with `--out x.hzpkg`
> the manifest is `x.hzpipeline`, and the pair can be moved or renamed together.
> The manifest records every step's argv **and** the command that reverses it. A
> step that fails stops the run, keeps its logs, and the manifest is still written
> with `"ok": false`. A missing binary is refused before the input is touched.

## Quick start

```bash
# 1. get an engine into bin/ (the sync-binaries workflow does this in CI)
gh release download -R drsamonline/ziptastic --pattern 'ziptastic-*-linux-x86_64' --dir bin/

# 2. see what the shipped profiles would do
heavenzip validate
heavenzip list-profiles

# 3. plan, then run
heavenzip compress notes.txt --dry-run
heavenzip compress notes.txt
heavenzip decompress notes.txt.hzpkg --out restored.txt

# 4. measure every profile against a corpus
heavenzip bench tests/fixtures/

# 5. let it find the best combination for one file, and keep it as a profile
heavenzip autotune big-corpus.tar
heavenzip autotune big-corpus.tar --write best-for-tarballs --goal ratio

# 6. or write all three trade-offs at once and pick with your eyes
heavenzip autotune big-corpus.tar --templates ./templates
```

`compress` verifies its own output by default: it reverses the archive it just
wrote and compares the bytes, because an exit code of 0 is not proof. `paq8px -8`
runs out of memory, writes a 14-byte stub and returns 0 — with verification off,
that archive would have been handed over as a success. `--no-verify` skips the
check when the time matters more.

`autotune` runs the combinations the tools in `bin/` make possible, ranks them by
measured size, and then proves each one by reversing it — smallest first — so a
candidate that cannot restore its own output is reported rather than ranked.

It reports three winners, because "best" is two questions. On a 120 KB file:

| goal | pipeline | ratio | time |
|---|---|---|---|
| smallest | `paq8` | 0.1776 | 31.0 s |
| fastest | `z9` | 0.1927 | 0.31 s |
| balanced | `z9` | 0.1927 | 0.31 s |

100× the time for 8 % of the size is a trade a person should make deliberately, not
a number to be handed. `--goal` picks which one `--write` saves; `--templates <dir>`
writes `best-ratio.ini`, `best-speed.ini` and `best-balanced.ini` side by side.

## Before you change anything

`docs/TRAPS.md` — ten traps this repository has already sprung, including the ones
that only appear in a release artefact and the ones that fail silently in CI.

## Build plan

The plan has eight phases (`AGENT_PROMPT.md` §12 asks for this table to be kept
here after every phase; it was not, and the prose above drifted away from it).

| Phase | Status | Notes |
|---|---|---|
| 0 | done | CLI skeleton, INI parser |
| 1 | done | content detector — magic bytes, then a printable-ratio test |
| 2 | done | profile matcher, dry-run dispatcher |
| 3 | done | real dispatcher: spawns each step, keeps logs, stops on failure |
| 4 | done | ziptastic integration; `<input>.hzpipeline` manifest with reverse args |
| 5 | done | external-process tier — steps whose binary is not ziptastic |
| 6 | done | `validate`, and the bench harness |
| 7 | done | `docs/PROFILES.md`, `docs/PIPELINE.md` |

## What ships

A release bundle carries the engine, fetched by `sync-binaries`, and the other
programs the shipped profiles name in `bin/` (`precomp`, `xz`, `7z-wrap`,
`arc-wrap`, `zpaq-wrap`); `gzip` and the `zstd` profile use tools on `PATH`. The
bundle also includes `srep` and `paq8px` with their source, as
[docs/PACKAGING.md](docs/PACKAGING.md) records; every step that names them is
optional, so a bundle without them still runs.

## Profile catalog

A release bundle carries the engine and the other programs the shipped profiles
name in `bin/` (`precomp`, `xz`, `7z-wrap`, `arc-wrap`, `zpaq-wrap`); `gzip` and
the `zstd` profile use tools on `PATH`. Steps marked *optional* are dropped with a
notice when their tool is absent, which is why `text` still compresses on a machine
without srep. `heavenzip list-profiles` prints the current list.

| Profile | detect | Pipeline | What it is for |
|---|---|---|---|
| `plain` (default) | `any` | ziptastic `-9` | anything |
| `text` | `text` | srep `-m3f` (optional) → ziptastic `-9` | prose, logs, source |
| `media` | `media` | ziptastic `-9` (the engine links preflate) | photos, PDFs, audio |
| `strong` | `any` | paq8px `-8` (optional) | strongest shippable path |
| `max-ratio` | `any` | srep `-m5f` (optional) → paq8px `-8` (optional) | last resort, slow and small |
| `max-deflate` | `media` | precomp → srep `-m3f` (optional) → xz `-9` | DEFLATE streams inside containers |
| `max-ratio-7z` | `media` | precomp → srep `-m3f` (optional) → 7z | DEFLATE streams with a 7-Zip tail |
| `freearc-9b` | `any` | srep `-m5f` (optional) → xz `-9` | FreeArc's `9b` chain |
| `fa-p` | `media` | precomp → srep `-m3f` (optional) → xz `-9` | FreeArc's `#p` chain |
| `fa-precomp-srep-zstd` | `media` | precomp → srep `-m3f` (optional) → zstd `-22` | FreeArc's precomp + srep + zstd chain |
| `audio` | `wav` | xz `--delta=dist=2 --lzma2=preset=9` | integer PCM WAV audio |
| `bmp` | `bmp` | ziptastic `-9` | uncompressed BMP bitmaps |
| `sevenzip` | `any` | 7z-wrap | 7-Zip, through the adapter |
| `freearc` | `any` | arc-wrap | FreeArc, through the adapter |
| `zstd` | `any` | zstd `-19` (on PATH) | alternate terminal compressor |
| `xz` | `any` | xz `-9` (bundled) | alternate terminal compressor |
| `gzip` | `any` | gzip `-9` (on PATH) | alternate terminal compressor |
| `zpaq` | `any` | zpaq-wrap | alternate terminal compressor |

Writing another one is a file, not a patch: [docs/PROFILES.md](docs/PROFILES.md).
How a payload is made and undone: [docs/PIPELINE.md](docs/PIPELINE.md).

## Support

<img src="docs/assets/support-portrait.jpg" width="72" height="72" alt="Dr. Sohil Momin" align="left" style="border-radius:50%;margin-right:1rem">

Free, offline, accountless — and staying that way. If it earned its keep:

| | |
|---|---|
| UPI (India) | `drsohilboi@ybl` — payee Dr. Sohil Momin, open amount, or scan [the QR](docs/assets/upi-qr.svg) |
| GitHub Sponsors | [github.com/sponsors/drsamonline](https://github.com/sponsors/drsamonline) |
| Ko-fi | [ko-fi.com/matneo](https://ko-fi.com/matneo) |
| PayPal | [paypal.me/drsohilmomin](https://paypal.me/drsohilmomin?locale.x=en_GB&country.x=IN) |
| My books | [Amazon author store](https://www.amazon.com/stores/author/B08ZT331LY/allbooks?ccs_id=aed72b9f-71d9-41dc-adee-e9368a317acc) |
| More apps | [drsamonline.github.io](https://drsamonline.github.io/) |
| Email | [sohilmomin2000@gmail.com](mailto:sohilmomin2000@gmail.com) |

Nothing is gated behind it: no accounts, no tracking, no network requests.