---
name: beaver-cpp-development
description: Core Beaver C++23/CMake workflow for component tracing, safe edits, build, and tests.
---

# Beaver C++ development

## Orient

1. Read `README.md` and the relevant `project/docs/` document.
2. Identify the owner: `src/Beaver/`, `src/Graphite/`, `src/Beaver/API/`, or
   active `src/Plugins/Logs/`.
3. Trace headers, sources, CMake target/registration, and existing tests.
4. Use active source only; `project/archive/` and old implementations are
   historical evidence.
5. Inspect nearby code and repository state; preserve unrelated work.

## Change gate

- Define acceptance criteria and source of truth before editing.
- Stop and trace the full dependency chain if public ABI, serialization, plugin
  output paths, ownership, or multiple components are affected.
- Keep C++23, ownership, thread safety, naming, logging, and CMake patterns.
- Prefer existing helpers and the smallest complete root-cause fix.
- Add focused regression tests for introduced/fixed behavior.
- Raise `@version` by `0.1` for each modified source/header with that tag.

## Validate

Use the narrowest target/test:

```sh
project/tools/run-tests.sh --configure --no-build --list
project/tools/run-tests.sh -t <target> <test-name>
project/tools/run-tests.sh --no-build <test-name>
```

Reconfigure after CMake/dependency changes. Use raw CMake/CTest only when the
runner is insufficient. See `project/docs/TESTING.md`.

## Finish

- Review diff for unintended ABI/on-disk/public interface changes.
- Report files, assumptions, commands/results, and platform limitations.
- Do not claim cross-platform validation from one compiler/OS.
