---
name: beaver-cpp-development
description: Core Beaver C++23/CMake workflow for component tracing, safe edits, build, and tests.
---

# Beaver C++ development

## Orient

1. Read `README.md`, the relevant `project/docs/` document, and
   `project/tools/README.md` for the validation workflow.
2. Identify the owner: `src/Beaver/`, `src/Graphite/`, `src/Beaver/API/`, or
   active `src/Plugins/Logs/`.
3. Trace headers, implementations, CMake targets, active registrations,
   callers/adapters, persistence, and existing tests.
4. Use active source only; `project/archive/` and old implementations are
   historical evidence.
5. Inspect nearby code and repository state; preserve unrelated work and
   existing dirty changes.

## Change gate

- Define acceptance criteria and the authoritative code/docs before editing.
- Stop and trace the full dependency chain if public ABI, serialization, plugin
  output paths, ownership, app-state threading, or multiple components are
  affected.
- Keep C++23, ownership, thread safety, naming, logging, and CMake patterns.
- Prefer existing helpers and the smallest complete root-cause fix.
- Update all source, action, adapter, registration, and consumer surfaces for a
  coordinated interface change; do not rely on C++ interface defaults for new
  plugin behavior.
- Add focused regression tests for introduced/fixed behavior. Test observable
  data or state, not only counts, existence, or implementation constants.
- Raise `@version` by `0.1` for each modified source/header with that tag.

## Validate

Use the active build's discovered CTest names as the source of truth. Start
with the narrowest test that covers the change; build its target when needed
instead of rebuilding the whole project:

```sh
project/tools/run-tests.sh --configure --no-build --list
project/tools/run-tests.sh -t <target> <test-name>
project/tools/run-tests.sh --no-build <test-name>
```

Test names passed to the runner are exact CTest names. Reconfigure after
CMake/dependency changes. Use raw CMake/CTest only when the runner is
insufficient. See `project/docs/TESTING.md`, which contains the current target
names and raw commands.

## Finish

- Review diff for unintended ABI/on-disk/public interface changes.
- Update directly affected source-adjacent or `project/docs/` documentation.
- Report files, assumptions, commands/results, and platform limitations.
- Do not claim cross-platform validation from one compiler/OS.
