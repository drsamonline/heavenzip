#!/usr/bin/env bash
# legacy-manifest.sh — archives written before the `--out` naming fix still restore.
#
# `compress a.txt --out b.hzpkg` used to write the manifest as `a.txt.hzpipeline`,
# so `decompress b.hzpkg` looked for `b.hzpipeline` and found nothing. The manifest
# always recorded the payload it produced, so the payload's directory is searched
# for a manifest naming it. The fixture is that old layout: a manifest named after
# its input, beside a payload with a different name.
#
# If the payload was renamed as well, no manifest names the file the caller asked
# for; a single manifest whose recorded payload is gone is then the only record
# left, so it is used. Two such orphans are refused rather than guessed between.
#
#   tests/legacy-manifest.sh <path-to-heavenzip> <fixtures-dir>
set -euo pipefail

case "${OS:-}" in
  Windows_NT) echo "skip: POSIX shell fixture (Windows)"; exit 0 ;;
esac

BIN="${1:?usage: legacy-manifest.sh <heavenzip> <fixtures-dir>}"
FIXTURES="${2:?usage: legacy-manifest.sh <heavenzip> <fixtures-dir>}"
PAYLOAD="$FIXTURES/legacy/archived.hzpkg"
MANIFEST="$FIXTURES/legacy/note.txt.hzpipeline"

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

NEW="$WORK/new"
mkdir -p "$NEW"
cp "$PAYLOAD" "$MANIFEST" "$NEW/"
# Sorts before the real manifest and names a different payload: a scan that took
# the first `.hzpipeline` it saw would pick this one and fail to restore.
cat > "$NEW/aaa-decoy.hzpipeline" <<'JSON'
{"steps":[{"step":"copy","argv":["cp","x","decoy.hzpkg"],"reverse":["cp","decoy.hzpkg","x"],"reverse_out_index":2,"produced":"decoy.hzpkg","ok_exit":[0]}]}
JSON

echo "-- decompress an archive whose manifest is named after its input"
( cd "$NEW" && "$BIN" decompress archived.hzpkg --out restored.txt 2> "$WORK/note" )
cmp "$NEW/restored.txt" "$PAYLOAD" ||
  { echo "FAIL: an old-named manifest was not found by the payload it records"; exit 1; }
grep -q 'note.txt.hzpipeline' "$WORK/note" ||
  { echo "FAIL: the run did not report which manifest it used"; exit 1; }

echo "-- two manifests claiming the same payload are refused, not guessed between"
mkdir -p "$WORK/ambiguous"
cp "$PAYLOAD" "$WORK/ambiguous/"
cp "$MANIFEST" "$WORK/ambiguous/one.hzpipeline"
cp "$MANIFEST" "$WORK/ambiguous/two.hzpipeline"
if ( cd "$WORK/ambiguous" && "$BIN" decompress archived.hzpkg --out out.txt > /dev/null 2>&1 ); then
  echo "FAIL: two manifests claimed the same payload and one was chosen anyway"
  exit 1
fi

echo "-- a legacy archive whose payload was renamed too, with one manifest left"
mkdir -p "$WORK/renamed"
cp "$PAYLOAD" "$WORK/renamed/renamed.hzpkg"
cp "$MANIFEST" "$WORK/renamed/moved.hzpipeline"
( cd "$WORK/renamed" && "$BIN" decompress renamed.hzpkg --out out.txt 2> "$WORK/renamed-note" )
cmp "$WORK/renamed/out.txt" "$PAYLOAD" ||
  { echo "FAIL: the lone manifest recording a payload that is gone was not used"; exit 1; }
grep -q 'moved.hzpipeline' "$WORK/renamed-note" ||
  { echo "FAIL: the run did not report which manifest it used"; exit 1; }

echo "-- two orphan manifests are refused, not guessed between"
mkdir -p "$WORK/orphans"
cp "$PAYLOAD" "$WORK/orphans/renamed.hzpkg"
cp "$MANIFEST" "$WORK/orphans/one.hzpipeline"
cp "$MANIFEST" "$WORK/orphans/two.hzpipeline"
if ( cd "$WORK/orphans" && "$BIN" decompress renamed.hzpkg --out out.txt > /dev/null 2>&1 ); then
  echo "FAIL: two manifests recorded absent payloads and one was chosen anyway"
  exit 1
fi

echo "-- no manifest anywhere still fails, and names the file it wanted"
mkdir -p "$WORK/none"
cp "$PAYLOAD" "$WORK/none/orphan.hzpkg"
if ( cd "$WORK/none" && "$BIN" decompress orphan.hzpkg --out out.txt > /dev/null 2>&1 ); then
  echo "FAIL: a payload with no manifest was reported as restored"
  exit 1
fi

echo "ok: old-named manifests are found by the payload they record"
