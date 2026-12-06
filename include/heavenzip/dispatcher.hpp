// dispatcher.hpp — turn a profile into the commands that would run.
//
// Phase 2 is the plan, not the execution: resolve which profile applies, refuse
// one that does not match the file, and print the argv that phase 3 will spawn.
// Nothing here starts a process.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "heavenzip/detector.hpp"
#include "heavenzip/ini.hpp"

namespace heavenzip {

struct StepCommand {
  std::string step;     // section name from the profile
  std::string program;  // step's bin, or ziptastic_bin from [general]
  std::vector<std::string> argv;      // program first, then its arguments
  std::vector<std::string> reverse;   // the command that undoes this step
  // Where in `reverse` the restored file is named. It is the last argument for the
  // `tool d IN OUT` convention, but brotli-shaped tools put it in the middle
  // (`-o OUT IN`), so the index is recorded rather than assumed.
  std::size_t reverse_out_index = 0;
  // What precedes the restore target when it sits inside a token (`-oFILE`).
  std::string reverse_out_prefix;
  // True when the program writes its result to stdout, so the runner points stdout
  // at the output file instead of at a log.
  bool stdout_to_output = false;
  // The path this step writes: the next step's input, or the archive for the last
  // step. Recorded because the reverse pass needs it and cannot derive it — a
  // stdout-writing step has no output argument to substitute, so without this the
  // reverse of such a step wrote its payload to the caller's terminal and left
  // nothing on disk for the next reverse step to read.
  std::string produced;
  // Exit codes this step treats as success. Recorded in the manifest so the reverse
  // pass applies the same rule in the other direction.
  std::vector<int> ok_exit{0};

  // Shell-quoted for humans: `bin/ziptastic.exe -c lzma -9 "in put.txt"`.
  std::string shell_line() const;
};

struct Plan {
  std::string profile;   // profile name, for the message and the manifest
  std::string detect;    // the profile's detect rule
  FileClass found;       // what the input actually is
  std::filesystem::path input;
  std::filesystem::path output;    // <input>.hzpkg unless --out
  std::filesystem::path manifest;  // <input>.hzpipeline
  std::vector<StepCommand> steps;
  // Steps the profile declared `optional` and whose tool is not present. The plan is
  // what actually runs, so these are already gone from `steps`; the notices exist so
  // the caller can say so once, in a sentence, instead of failing or staying silent.
  std::vector<std::string> notices;
};

// Where relative programs are also looked for, added by the CLI at startup: the
// directory holding the executable (a bundle's root), its parent (the repository
// root above `build/`), and the parent of a `--config` directory. A profile's
// `bin/ziptastic.exe` and a manifest's `bin/ziptastic` are relative to the install,
// not to whatever directory the user happens to be standing in.
void add_program_base(const std::filesystem::path& base);

// True when the program can be found: an explicit path must exist, a bare name is
// looked up on PATH. Used by the pre-flight check and by `validate`.
bool program_available(const std::string& program);

// The path that will actually be spawned: the name as configured if it exists,
// otherwise the same name with the platform's suffix convention applied
// (`bin/srep.exe` -> `bin/srep` on POSIX; `bin/srep` -> `bin/srep.exe` on
// Windows). Empty when neither exists. `program_available` is this, non-empty.
std::string resolve_program(const std::string& program);

// The path to spawn: like `resolve_program`, but a name found relative to an
// install base is returned anchored (`/opt/heavenzip/bin/ziptastic`), because the
// process is started from an arbitrary working directory. Manifests keep the
// relative name; the runner calls this at spawn time.
std::string anchored_program(const std::string& program);

// Resolve the profile and build the plan. Throws std::runtime_error when the
// profile does not match the file, or when a step's program cannot be resolved.
//
// The intermediate names are part of the contract: step i reads what step i-1
// wrote, and those files live beside the output as <output>.<step>.tmp so a
// failed run leaves evidence rather than a mystery.
Plan build_plan(const MasterConfig& master, const Profile& profile, const std::string& profile_name,
                const std::filesystem::path& input, const std::filesystem::path& output);

}  // namespace heavenzip
