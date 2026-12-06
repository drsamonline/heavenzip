// pipeline.hpp — run a plan, and write the manifest that undoes it.
//
// AGENT_PROMPT.md section 6: `<input>.hzpkg` holds the payload and
// `<input>.hzpipeline` describes the reverse pipeline as JSON. The manifest is the
// only record of how the payload was made, so it is written before the run can be
// called a success and it names every step's argv in both directions.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "heavenzip/dispatcher.hpp"

namespace heavenzip {

struct StepOutcome {
  std::string step;
  int exit_code = 0;
  double seconds = 0.0;
  std::filesystem::path stdout_log;
  std::filesystem::path stderr_log;
};

struct RunOutcome {
  bool ok = false;
  std::string failed_step;   // empty when ok
  int exit_code = 0;
  std::string detail;        // last lines of the failing step's stderr
  std::vector<StepOutcome> steps;
};

// Spawn every step in order. Stops at the first non-zero exit, keeping the logs
// and the intermediates, because a failed pipeline that leaves evidence is worth
// more than one that cleans up after itself.
RunOutcome run_plan(const Plan& plan);

// Write the JSON manifest. `reverse` per step is the command that undoes it:
// `<bin> d <out> <in>` by convention, recorded explicitly so a reader never has to
// guess what the reverse of a step is.
void write_manifest(const Plan& plan, const RunOutcome& outcome);

// The reverse plan read back out of a manifest: steps in reverse order, each with
// the argv recorded for it.
struct ReverseStep {
  std::string step;
  std::vector<std::string> argv;
  // Where the restored file is named inside `argv`. Recorded per step because a
  // brotli-shaped tool puts it in the middle (`-o OUT IN`), not last.
  std::size_t out_index = 0;
  bool stdout_to_output = false;   // the reverse writes its result to stdout
  // When the restore target sits inside a token rather than being one — precomp's
  // `-oFILE` is the case — this holds what precedes it, so the substitution rebuilds
  // the token instead of replacing it and dropping the switch.
  std::string out_prefix;
  // What this step wrote going forward. The reverse of a stdout-writing step in the
  // middle of a chain has no output argument, so this is the only way to know where
  // its payload belongs.
  std::string produced;
  // The forward step's accepted exit codes, applied to the reverse too: the same tool
  // reports the same non-fatal conditions in both directions.
  std::vector<int> ok_exit{0};
};
std::vector<ReverseStep> read_reverse_plan(const std::filesystem::path& manifest);

// Run a manifest's reverse steps, writing the restored file to `out`. `container`
// is the payload the caller named; when it differs from the archive the manifest
// recorded (moved or renamed since), the steps read the caller's file instead.
RunOutcome run_reverse(const std::filesystem::path& manifest, const std::filesystem::path& out,
                       const std::filesystem::path& container = {});

// The manifest for a payload, found by what the manifest records rather than by its
// own name — the fallback for archives written when the manifest was named after
// the input. Three tiers, strongest evidence first: a manifest whose recorded
// payload path is exactly `pkg`; a unique manifest recording the same payload
// filename; and, when neither finds anything, a single manifest whose recorded
// payload no longer exists (the pair was renamed). Ambiguity at any tier that is
// actually consulted returns an empty path rather than a guess.
std::filesystem::path find_manifest_for(const std::filesystem::path& pkg);

}  // namespace heavenzip
