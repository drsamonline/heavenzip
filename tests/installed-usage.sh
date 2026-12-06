#!/usr/bin/env bash
# installed-usage.sh — a bundle must work from any directory, not only its own.
#
# Every program a profile names is relative to the install (`bin/ziptastic.exe`,
# and `bin/ziptastic` in a manifest), so the first version of this orchestration
# only ran while the caller happened to stand in the bundle root: `compress`
# refused (exit 1) and `decompress` died with `exec bin/ziptastic` (exit 127)
# anywhere else. CI never saw it because it `cd`s into the extracted directory
# first. This test reproduces the installed layout, then runs both commands (a)
# from an unrelated directory through an absolute path, and (b) through PATH, and
# restores an archive in a third directory that has no `bin/` at all.
#
#   tests/installed-usage.sh <path-to-heavenzip> <fixtures-dir> [repo-root]
set -euo pipefail

case "${OS:-}" in
  Windows_NT) echo "skip: POSIX shell fixture (Windows)"; exit 0 ;;
esac

BIN="${1:?usage: installed-usage.sh <heavenzip> <fixtures-dir> [repo-root]}"
FIXTURES="${2:?usage: installed-usage.sh <heavenzip> <fixtures-dir> [repo-root]}"
ROOT="${3:-$(cd "$(dirname "$0")/.." && pwd)}"

ENGINE="$(ls -1 "$ROOT"/bin/ziptastic-* 2>/dev/null | head -1 || true)"
if [ -z "${ENGINE:-}" ]; then
  echo "skip: no engine in bin/ — run the sync-binaries workflow, or place a ziptastic release binary there"
  exit 0
fi

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

# The layout a release tarball unpacks to: the binary, bin/, config/ and docs side
# by side. bin/ and config/ are symlinks to the repository's, because copying 50 MB
# of binaries would make this test the slowest thing in the suite.
INSTALL="$WORK/install"
mkdir -p "$INSTALL"
cp "$BIN" "$INSTALL/heavenzip"
ln -s "$ROOT/bin" "$INSTALL/bin"
ln -s "$ROOT/config" "$INSTALL/config"

DATA="$WORK/data"
mkdir -p "$DATA"

# Big enough that the engine has something to do, still text so `plain` applies.
for name in first.txt second.txt; do
  for _ in $(seq 1 40); do cat "$FIXTURES/notes.txt"; done > "$DATA/$name"
done
cp "$DATA/first.txt" "$WORK/first.original"

echo "-- compress from $DATA, absolute path, cwd is not the install"
( cd "$DATA" && "$INSTALL/heavenzip" compress first.txt )
test -f "$DATA/first.txt.hzpkg" || { echo "FAIL: no archive was written"; exit 1; }

echo "-- decompress from $DATA, absolute path"
( cd "$DATA" && "$INSTALL/heavenzip" decompress first.txt.hzpkg --out restored.txt )
cmp "$WORK/first.original" "$DATA/restored.txt" ||
  { echo "FAIL: an archive restored from a non-install directory differs"; exit 1; }

echo "-- compress through PATH, cwd is not the install"
( cd "$DATA" && PATH="$INSTALL:$PATH" heavenzip compress second.txt )

echo "-- restore in a third directory that has no bin/ at all"
ELSEWHERE="$WORK/elsewhere"
mkdir -p "$ELSEWHERE"
mv "$DATA/second.txt.hzpkg" "$DATA/second.txt.hzpipeline" "$ELSEWHERE/"
mv "$DATA/second.txt" "$ELSEWHERE/second.original"
( cd "$ELSEWHERE" && PATH="$INSTALL:$PATH" heavenzip decompress second.txt.hzpkg --out back.txt )
cmp "$ELSEWHERE/second.original" "$ELSEWHERE/back.txt" ||
  { echo "FAIL: restore in an unrelated directory differs"; exit 1; }

echo "-- --out writes a manifest under the payload's name, and a renamed pair restores"
( cd "$DATA" && "$INSTALL/heavenzip" compress first.txt --out named.hzpkg )
test -f "$DATA/named.hzpipeline" ||
  { echo "FAIL: --out wrote no manifest beside the payload (found $(ls "$DATA"/*.hzpipeline | tr '\n' ' '))"; exit 1; }
cp "$DATA/named.hzpkg" "$ELSEWHERE/renamed.hzpkg"
cp "$DATA/named.hzpipeline" "$ELSEWHERE/renamed.hzpipeline"
( cd "$ELSEWHERE" && PATH="$INSTALL:$PATH" heavenzip decompress renamed.hzpkg --out renamed.out )
cmp "$WORK/first.original" "$ELSEWHERE/renamed.out" ||
  { echo "FAIL: a renamed archive did not restore from its new name"; exit 1; }

echo "ok: compress and decompress work outside the install directory and through PATH"
