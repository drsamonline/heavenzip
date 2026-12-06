cmake_minimum_required(VERSION 3.20)

project(heavenzip
  VERSION 1.0.0
  DESCRIPTION "CHCE orchestrator — chains prebuilt compression binaries into one pipeline"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(HEAVENZIP_BUILD_TESTS "Build the test suite" ON)

add_library(heavenzip_core STATIC
  src/orchestrator/ini.cpp
  src/orchestrator/detector.cpp
  src/orchestrator/dispatcher.cpp
  src/orchestrator/runner.cpp
  src/orchestrator/pipeline.cpp)
target_include_directories(heavenzip_core PUBLIC include)
target_compile_definitions(heavenzip_core PUBLIC HEAVENZIP_VERSION="${PROJECT_VERSION}")

add_executable(heavenzip src/main.cpp)
target_link_libraries(heavenzip PRIVATE heavenzip_core)

if(MSVC)
  target_compile_options(heavenzip_core PRIVATE /W4)
else()
  target_compile_options(heavenzip_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(HEAVENZIP_BUILD_TESTS)
  enable_testing()
  add_executable(unit_ini tests/unit/test_ini.cpp)
  target_link_libraries(unit_ini PRIVATE heavenzip_core)
  add_test(NAME unit.ini COMMAND unit_ini "${CMAKE_CURRENT_SOURCE_DIR}/config")

  add_executable(unit_detector tests/unit/test_detector.cpp)
  target_link_libraries(unit_detector PRIVATE heavenzip_core)
  add_test(NAME unit.detector COMMAND unit_detector "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")

  add_executable(unit_dispatcher tests/unit/test_dispatcher.cpp)
  target_link_libraries(unit_dispatcher PRIVATE heavenzip_core)
  add_test(NAME unit.dispatcher COMMAND unit_dispatcher "${CMAKE_CURRENT_SOURCE_DIR}/config"
                                                     "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")

  # The legacy manifest fallback's tiers: exact path, then unique filename, then a
  # lone orphan, with a refusal at each tier. `integration.legacy-manifest` exercises
  # the same code through the CLI; this one pins the ordering cheaply.
  add_executable(unit_manifest_lookup tests/unit/test_manifest_lookup.cpp)
  target_link_libraries(unit_manifest_lookup PRIVATE heavenzip_core)
  add_test(NAME unit.manifest-lookup COMMAND unit_manifest_lookup)

  # The phase-0 exit test, run as a test so it cannot rot: `heavenzip validate`
  # must succeed against the config this repository ships.
  add_test(NAME cli.validate COMMAND heavenzip validate --config "${CMAKE_CURRENT_SOURCE_DIR}/config")
  add_test(NAME cli.version COMMAND heavenzip version)

  # The phase-3 exit test: compress with stub binaries, decompress, compare bytes.
  # Phase 4: the same round trip against the real engine, skipped when bin/ is empty.
  add_test(NAME integration.real-engine
           COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/real-engine.sh"
                   "$<TARGET_FILE:heavenzip>" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
                   "${CMAKE_CURRENT_SOURCE_DIR}")

  # Do the profiles we ship work with the engine we ship? Nothing checked that, and
  # every shipped profile was passing `-c lzma -9` to an engine with no `-c` option.
  add_test(NAME integration.shipped-profiles
           COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/shipped-profiles.sh"
                   "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
                   "${CMAKE_CURRENT_SOURCE_DIR}")

  # The config we ship must drive the binaries we ship. `shipped-profiles` calls
  # the engine directly with each profile's arguments; this runs the CLI end to end
  # on `config/` — the same config a user gets — and compares the restored bytes.
  add_test(NAME integration.shipped-config
           COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/shipped-config.sh"
                   "$<TARGET_FILE:heavenzip>" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
                   "${CMAKE_CURRENT_SOURCE_DIR}")

  # The bundle is used from anywhere, not only from its own root: every program a
  # profile names is relative to the install, and `decompress` has no config of its
  # own to find the engine with. This reproduces an installed layout and runs both
  # commands from unrelated directories, one of them through PATH.
  add_test(NAME integration.installed-usage
           COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/installed-usage.sh"
                   "$<TARGET_FILE:heavenzip>" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
                   "${CMAKE_CURRENT_SOURCE_DIR}")

  # Archives from before the `--out` naming fix: the manifest was named after the
  # input, so it is found by the payload it records instead of by its own name.
  add_test(NAME integration.legacy-manifest
           COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/legacy-manifest.sh"
                   "$<TARGET_FILE:heavenzip>" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")

  # Phase 7's exit test: the worked example in docs/PROFILES.md must work.
  add_test(NAME integration.profile-from-docs
           COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/profile-from-docs.sh"
                   "$<TARGET_FILE:heavenzip>" "${CMAKE_CURRENT_SOURCE_DIR}"
                   "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")

  add_test(NAME integration.roundtrip
           COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/roundtrip.sh"
                   "$<TARGET_FILE:heavenzip>" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
endif()
