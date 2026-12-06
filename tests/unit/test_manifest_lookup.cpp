// test_manifest_lookup.cpp — the three tiers of find_manifest_for.
//
// The fallback exists for archives written before the manifest was named after the
// payload. Its tiers are ordered by the strength of the evidence, and each one has
// a refusal case, so they are pinned here rather than only through the CLI: an
// exact recorded path beats a shared filename, a unique filename beats the
// orphan guess, and two claimants at a consulted tier are refused.
//
// Manifests are real `.hzpipeline` files read through read_reverse_plan, not stubs,
// so a change to the manifest format shows up here too.
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "heavenzip/pipeline.hpp"

namespace fs = std::filesystem;
using namespace heavenzip;

namespace {

int g_failures = 0;
std::string g_current;
fs::path g_root;

void check(bool condition, const std::string& what, int line) {
  if (condition) return;
  std::cerr << "FAIL " << g_current << " (line " << line << "): " << what << "\n";
  ++g_failures;
}

#define CHECK(expr) check((expr), #expr, __LINE__)

fs::path dir(const std::string& name) {
  const fs::path path = g_root / name;
  fs::create_directories(path);
  return path;
}

void touch(const fs::path& path) {
  std::ofstream out(path);
  out << "payload bytes";
}

// A minimal manifest of the shape write_manifest produces: one copy step whose
// recorded payload is `produced`.
void write_manifest(const fs::path& file, const std::string& produced) {
  std::ofstream out(file);
  out << R"({"ok":true,"profile":"plain","input":"in.txt","output":")" << produced
      << R"(","steps":[{"step":"copy","argv":["cp","in.txt",")" << produced
      << R"("],"reverse":["cp",")" << produced
      << R"(","in.txt"],"reverse_out_index":2,"produced":")" << produced
      << R"(","ok_exit":[0]}]})";
}

// Run `body` with the process standing in `where`, restoring the old cwd after.
// The fallback resolves a manifest's relative payload against the cwd as well as
// against the manifest's own directory, so both need controlling.
template <typename Body>
void in_directory(const fs::path& where, Body body) {
  const fs::path previous = fs::current_path();
  fs::current_path(where);
  body();
  fs::current_path(previous);
}

void test_exact_path_beats_a_shared_filename() {
  g_current = "exact path beats a shared filename";
  const fs::path d = dir("exact-path");
  touch(d / "payload.hzpkg");
  // Both record the filename `payload.hzpkg`; only one records this path.
  write_manifest(d / "exact.hzpipeline", (d / "payload.hzpkg").string());
  write_manifest(d / "moved.hzpipeline", (d / "elsewhere" / "payload.hzpkg").string());
  CHECK(find_manifest_for(d / "payload.hzpkg") == d / "exact.hzpipeline");
}

void test_two_exact_paths_are_refused() {
  g_current = "two exact paths are refused";
  const fs::path d = dir("two-exact");
  touch(d / "payload.hzpkg");
  write_manifest(d / "one.hzpipeline", (d / "payload.hzpkg").string());
  write_manifest(d / "two.hzpipeline", (d / "payload.hzpkg").string());
  CHECK(find_manifest_for(d / "payload.hzpkg").empty());
}

void test_unique_filename_is_used_when_the_path_moved() {
  g_current = "unique filename is used when the path moved";
  const fs::path d = dir("filename-only");
  touch(d / "payload.hzpkg");
  // The recorded path does not exist; the name is the only link left.
  write_manifest(d / "old.hzpipeline", (d / "old-home" / "payload.hzpkg").string());
  CHECK(find_manifest_for(d / "payload.hzpkg") == d / "old.hzpipeline");
}

void test_two_filename_matches_are_refused() {
  g_current = "two filename matches are refused";
  const fs::path d = dir("two-filenames");
  touch(d / "payload.hzpkg");
  write_manifest(d / "one.hzpipeline", (d / "a" / "payload.hzpkg").string());
  write_manifest(d / "two.hzpipeline", (d / "b" / "payload.hzpkg").string());
  CHECK(find_manifest_for(d / "payload.hzpkg").empty());
}

void test_absolute_recorded_payload_is_matched() {
  g_current = "absolute recorded payload is matched";
  const fs::path d = dir("absolute");
  touch(d / "renamed.hzpkg");
  // Old builds that were given an absolute --out recorded an absolute payload.
  write_manifest(d / "m.hzpipeline", (d / "renamed.hzpkg").string());
  CHECK(find_manifest_for(d / "renamed.hzpkg") == d / "m.hzpipeline");
}

void test_payload_beside_its_manifest_is_not_an_orphan() {
  g_current = "a payload beside its manifest is not an orphan";
  const fs::path d = dir("beside");
  const fs::path elsewhere = dir("beside-cwd");
  touch(d / "archived.hzpkg");
  touch(d / "renamed.hzpkg");
  // The recorded payload is relative: it does not resolve from the caller's cwd,
  // but it sits beside the manifest, so this is `archived.hzpkg`'s manifest — not a
  // candidate for a differently named archive, even though it is the only one.
  write_manifest(d / "m.hzpipeline", "archived.hzpkg");
  in_directory(elsewhere, [&] { CHECK(find_manifest_for(d / "renamed.hzpkg").empty()); });
}

void test_relative_payload_missing_beside_its_manifest_is_an_orphan() {
  g_current = "a missing relative payload makes the manifest an orphan";
  const fs::path d = dir("beside-missing");
  const fs::path elsewhere = dir("beside-missing-cwd");
  touch(d / "renamed.hzpkg");
  // The same relative record, and the payload is gone where it was recorded, beside
  // the manifest as well as relative to the cwd: a lone orphan.
  write_manifest(d / "m.hzpipeline", "archived.hzpkg");
  in_directory(elsewhere,
               [&] { CHECK(find_manifest_for(d / "renamed.hzpkg") == d / "m.hzpipeline"); });
}

void test_lone_orphan_is_used() {
  g_current = "a lone orphan is used";
  const fs::path d = dir("orphan");
  touch(d / "renamed.hzpkg");
  // Payload and manifest both renamed: the recorded payload is gone.
  write_manifest(d / "gone.hzpipeline", (d / "archived.hzpkg").string());
  CHECK(find_manifest_for(d / "renamed.hzpkg") == d / "gone.hzpipeline");
}

void test_two_orphans_are_refused() {
  g_current = "two orphans are refused";
  const fs::path d = dir("two-orphans");
  touch(d / "renamed.hzpkg");
  // Different recorded payloads, neither present: picking either would be a guess.
  write_manifest(d / "one.hzpipeline", (d / "archived.hzpkg").string());
  write_manifest(d / "two.hzpipeline", (d / "something-else.hzpkg").string());
  CHECK(find_manifest_for(d / "renamed.hzpkg").empty());
}

void test_a_filename_match_is_preferred_to_an_orphan() {
  g_current = "a filename match is preferred to an orphan";
  const fs::path d = dir("name-beats-orphan");
  touch(d / "payload.hzpkg");
  // `named` records this filename at a path that is gone — it is both a filename
  // match and an orphan. The weaker filename tier is still what chose it, so it is
  // returned instead of being lost to the orphan count.
  write_manifest(d / "named.hzpipeline", (d / "elsewhere" / "payload.hzpkg").string());
  write_manifest(d / "orphan.hzpipeline", (d / "gone.hzpkg").string());
  CHECK(find_manifest_for(d / "payload.hzpkg") == d / "named.hzpipeline");
}

void test_a_name_match_suppresses_the_orphan_tier() {
  g_current = "a name match suppresses the orphan tier";
  const fs::path d = dir("no-orphan-when-named");
  touch(d / "payload.hzpkg");
  // Two manifests share the filename: that ambiguity is not resolved by noticing
  // that the third manifest is an orphan. Nothing is returned.
  write_manifest(d / "one.hzpipeline", (d / "a" / "payload.hzpkg").string());
  write_manifest(d / "two.hzpipeline", (d / "b" / "payload.hzpkg").string());
  write_manifest(d / "orphan.hzpipeline", (d / "gone.hzpkg").string());
  CHECK(find_manifest_for(d / "payload.hzpkg").empty());
}

void test_nothing_to_find_returns_empty() {
  g_current = "nothing to find returns empty";
  const fs::path empty = dir("none");
  touch(empty / "orphan.hzpkg");
  CHECK(find_manifest_for(empty / "orphan.hzpkg").empty());

  g_current = "an unreadable manifest is ignored";
  const fs::path broken = dir("broken");
  touch(broken / "renamed.hzpkg");
  std::ofstream(broken / "broken.hzpipeline") << "not a manifest";
  CHECK(find_manifest_for(broken / "renamed.hzpkg").empty());
}

}  // namespace

int main() {
  const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
  g_root = fs::temp_directory_path() / ("heavenzip-manifest-lookup-" + std::to_string(stamp));
  fs::create_directories(g_root);

  test_exact_path_beats_a_shared_filename();
  test_two_exact_paths_are_refused();
  test_unique_filename_is_used_when_the_path_moved();
  test_two_filename_matches_are_refused();
  test_absolute_recorded_payload_is_matched();
  test_payload_beside_its_manifest_is_not_an_orphan();
  test_relative_payload_missing_beside_its_manifest_is_an_orphan();
  test_lone_orphan_is_used();
  test_two_orphans_are_refused();
  test_a_filename_match_is_preferred_to_an_orphan();
  test_a_name_match_suppresses_the_orphan_tier();
  test_nothing_to_find_returns_empty();

  std::error_code ignored;
  fs::remove_all(g_root, ignored);
  if (g_failures != 0) {
    std::cerr << g_failures << " manifest-lookup checks failed\n";
    return 1;
  }
  std::cout << "ok: manifest lookup tiers\n";
  return 0;
}
