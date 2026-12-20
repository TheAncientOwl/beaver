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
3. Trace includes and CMake targets before editing. Archived plugin generations
   are not active implementations; do not copy them into active plugin code.

## Logs-plugin workflow

For `src/Plugins/Logs/RegexTaggedTextFile/`:

- Confirm whether the change belongs in shared API code or only the
  `RegexTaggedTextFile` plugin.
- Read the plugin's `CMakeLists.txt`, interface headers, implementation headers,
  and `test/` directory.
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
- Use Ninja when available. A typical configure/build from the repository root:

  ```sh
  cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
  cmake --build build
  ctest --test-dir build --output-on-failure
  ```

- For faster iteration, build the specific plugin target when its name is known,
  then run the relevant CTest test names:

  ```sh
  cmake --build build --target <target>
  ctest --test-dir build -R '<test-filter>' --output-on-failure
  ```

- CI covers Linux, macOS, and Windows. Call out platform-specific code or
  verification gaps rather than claiming all-platform success.
- Existing `build/` may be stale or platform-specific. Reconfigure when CMake
  files or dependencies changed.

## Change discipline

- Do not silently change public interfaces, plugin directories/names, output
  paths, or serialized/on-disk formats.
- Follow existing ownership and thread-safety patterns; account for mmap,
  worker-thread, SQLite, and shared-library boundaries.
- Surface build/test failures with the relevant target and diagnostic. Do not
  treat a configure/build retry as validation unless it is successful.
- Keep unrelated changes out of the diff. If work exposes a pre-existing issue,
  report it separately unless tightly coupled to the requested change.
