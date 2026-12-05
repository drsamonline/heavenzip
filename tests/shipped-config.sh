#!/usr/bin/env bash
# shipped-config.sh — the config we ship must drive the binaries we ship.
#
# `shipped-profiles` calls the engine directly with each profile's arguments.
# `real-engine` builds a config of its own. Neither runs the CLI against `config/`,
# which is the thing a user actually gets: `ziptastic_bin = bin/ziptastic.exe`
# while a Linux release is `bin/ziptastic-<version>-linux-x86_64`. That mismatch
# made the first `compress` on Linux exit 1 — and every dry-run test passed,
# because a plan never resolves a program.
#
# This runs the default profile for real, then reverses the archive it wrote and
# compares the bytes. It skips when no engine is in bin/, like the other
# integration tests, because a fresh clone has none.
#
#   tests/shipped-config.sh <path-to-heavenzip> <fixtures-dir> [repo-root]
set -euo pipefail

case "${OS:-}" in
  Windows_NT) echo "skip: POSIX shell fixture (Windows)"; exit 0 ;;
esac

BIN="${1:?usage: shipped-config.sh <heavenzip> <fixtures-dir> [repo-root]}"
FIXTURES="${2:?usage: shipped-config.sh <heavenzip> <fixtures-dir> [repo-root]}"
ROOT="${3:-$(cd "$(dirname "$0")/.." && pwd)}"

ENGINE="$(ls -1 "$ROOT"/bin/ziptastic-* 2>/dev/null | head -1 || true)"
if [ -z "${ENGINE:-}" ]; then
  echo "skip: no engine in bin/ — run the sync-binaries workflow, or place a ziptastic release binary there"
  exit 0
fi
echo "engine: $ENGINE"

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

# `ziptastic_bin = bin/ziptastic.exe` is relative, so the CLI must run from the
# repository root for that path to mean anything — this is how a user runs it.
cd "$ROOT"

# Big enough that the engine has something to do, still text so `plain` applies.
cp "$FIXTURES/notes.txt" "$WORK/original.txt"
for _ in $(seq 1 40); do cat "$WORK/original.txt"; done > "$WORK/input.txt"
cp "$WORK/input.txt" "$WORK/original.txt"

echo "-- compress with the shipped config (no --dry-run, no --profile)"
"$BIN" compress "$WORK/input.txt" --config "$ROOT/config"

test -f "$WORK/input.txt.hzpkg" || { echo "FAIL: no .hzpkg was written"; exit 1; }
test -f "$WORK/input.txt.hzpipeline" || { echo "FAIL: no .hzpipeline was written"; exit 1; }
grep -q '"profile": "plain"' "$WORK/input.txt.hzpipeline" ||
  { echo "FAIL: the default profile did not run"; exit 1; }
grep -q '"ok": true' "$WORK/input.txt.hzpipeline" ||
  { echo "FAIL: the manifest says the run failed"; exit 1; }

raw=$(wc -c < "$WORK/original.txt")
packed=$(wc -c < "$WORK/input.txt.hzpkg")
echo "   $raw -> $packed bytes"
if [ "$packed" -ge "$raw" ]; then
  echo "FAIL: the engine produced nothing smaller ($raw -> $packed)"
  exit 1
fi

echo "-- decompress with the shipped config"
"$BIN" decompress "$WORK/input.txt.hzpkg" --out "$WORK/restored.txt"
cmp "$WORK/original.txt" "$WORK/restored.txt" ||
  { echo "FAIL: the shipped config does not round trip"; exit 1; }

echo "ok: shipped config compressed and restored byte for byte ($raw -> $packed bytes)"
