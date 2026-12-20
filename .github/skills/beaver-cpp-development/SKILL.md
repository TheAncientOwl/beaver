---
name: beaver-cpp-development
description: Project-specific workflow for safe analysis and implementation changes in Beaver's C++23/CMake app, Graphite framework, API, and versioned logs plugins.
---

# Beaver C++ development

Use this skill for Beaver implementation, debugging, review, test, and build
tasks. It complements, and does not replace, repository documentation.

## Start with the component map

1. Read [README.md](../../../README.md) and the relevant document under
   [project/docs](../../../project/docs/) for architectural context.
2. Locate the owning component:
   - `src/Beaver/` application state, views, and API consumers.
   - `src/Graphite/` framework/application infrastructure.
   - `src/Beaver/API/` plugin-facing contracts and shared data.
   - `src/Plugins/Logs/` logs plugins.
3. Trace the complete call path: public interface, implementation, includes,
   CMake target/dependencies, registration, and tests.
4. Check repository state and nearby code before editing. Preserve unrelated
   work and follow existing patterns rather than introducing a parallel style.
5. Treat archived plugin generations under `project/archive/` and old files
   under `src/` as historical evidence only unless the task explicitly targets
   archived code. They are not active implementations.

## Investigation gate

Before changing code, establish:

- The requested behavior and measurable acceptance criteria.
- The exact component and source of truth for the behavior.
- Which public interfaces, on-disk formats, plugin names/paths, or ABI could be
  affected.
- The relevant thread, lifetime, and ownership model.
- Existing tests and the smallest target that would fail without the change.

Stop and re-evaluate if the evidence points to a change in multiple components.
Trace and update the full dependency chain rather than patching only the first
visible symptom.

## Implementation checklist

- Make the smallest complete change that fixes the root cause.
- Prefer existing helpers and target interfaces to new abstractions.
- Preserve C++23 types and ownership; guard shared state and plugin boundaries.
- Do not alter public interfaces or serialized/on-disk formats without explicit
  scope and a coordinated migration.
- For ABI changes, inspect every implementation, host adapter, registration,
  export macro, test, and user of the changed contract.
- Keep UI, framework, API, plugin, and storage concerns in their owning
  components.
- Add focused tests for behavior that is introduced or fixed. A test should fail
  without the change and cover its regression or edge case.

## Logs-plugin workflow

For `src/Plugins/Logs/RegexTaggedTextFile/`:

- Confirm whether the change belongs in shared API code or only the
  `RegexTaggedTextFile` plugin.
- Read the plugin's `CMakeLists.txt`, interface headers, implementation headers,
  and `test/` CMake/test directory.
- Keep `IBeaverLogsPlugin` lifecycle and method semantics consistent. Any ABI
  or interface change must be coordinated across implementations and consumers.
- Check which parser/storage technologies the version uses (RE2, SQLite,
  mmap/parallel import, or Scrolls/custom storage) and preserve its concurrency
  and ownership model.
- Verify parent registration in `src/Plugins/Logs/CMakeLists.txt` and target
  output directories/names.
- Add or update focused tests in the plugin's existing `test/` structure.
  Prefer behavior and regression coverage over tests that restate
  implementation details.

## CMake and build workflow

- Preserve C++23 and cross-platform intent. Prefer existing target interfaces,
  compile options, and dependency patterns.
- Use the repository runner for focused validation:

  ```sh
  project/tools/run-tests.sh --configure --no-build --list
  project/tools/run-tests.sh -t <target> <test-name>
  project/tools/run-tests.sh --no-build <test-name>
  ```

- Use raw CMake/CTest only when a runner option is insufficient:

  ```sh
  cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
  cmake --build build --target <target>
  ctest --test-dir build -R '<test-filter>' --output-on-failure
  ```

- Reconfigure with `--configure` after CMake or dependency changes. The existing
  `build/` directory may be stale or platform-specific.
- CI covers Linux, macOS, and Windows. Call out platform-specific code or
  verification gaps rather than claiming all-platform success.
- Consult [project/docs/TESTING.md](../../../project/docs/TESTING.md) for the
  current target names and test filters.

## Change discipline

- Do not silently change public interfaces, plugin directories/names, output
  paths, or serialized/on-disk formats.
- Follow existing ownership and thread-safety patterns; account for mmap,
  worker-thread, SQLite, and shared-library boundaries.
- Surface build/test failures with the relevant target and diagnostic. Do not
  treat a configure/build retry as validation unless it is successful.
- Keep unrelated changes out of the diff. If work exposes a pre-existing issue,
  report it separately unless tightly coupled to the requested change.

## Completion check

Before finishing:

- Review the diff for unrelated edits and unintended public/ABI changes.
- Confirm the implementation is in the active component, not an archive or
  historical plugin generation.
- Run the smallest relevant build and test target; inspect failures and fix
  the root cause rather than suppressing them.
- State exactly what was validated, what was not, and any platform-specific
  limitation. Include assumptions only when they cannot be resolved from
  repository evidence.
