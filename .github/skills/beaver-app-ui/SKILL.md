---
name: beaver-app-ui
description: Beaver views, Graphite/ImGui integration, app state, menus, notifications, and UI lifecycle.
---

# Beaver application UI

Load with `beaver-cpp-development` for application-view/state work.

## View ownership

- Keep dedicated views separate and register them in `Beaver.cpp`/CMake.
- Derive closable windows from `TSoftCloseableView`.
- Pass the backing state to `ImGui::Begin(name, &active)` so the X closes the
  view and the Views menu can reopen it.
- Keep import/plugin/storage persistence and worker operations in application
  logic, not rendering callbacks.

## Storage view

- Separate `StorageView`.
- Columns: `Plugin | Path | Size | Actions`.
- Use side-by-side icon buttons for Import and Delete with tooltips.
- Import loads parsed plugin storage.
- Delete removes parsed storage only, then history; the source remains.
- Size is internal cache size.
- Report missing plugins/files or operation failures through notifications.

## UI concurrency

- Worker operations must communicate through existing thread-safe state/queues.
- Do not mutate plugin libraries, plugin instances, or import state from
  render-time threads except through established application entry points.
- Preserve double-buffer sync/reset behavior when switching loaded data.
