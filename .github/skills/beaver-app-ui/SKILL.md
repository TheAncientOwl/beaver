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
- Put state mutation for `FiltersView` and `LogsTableView` in their action
  handlers, then route UI commands through the established dispatcher/action
  payloads.
- Keep import/plugin/storage persistence and worker operations in
  `BeaverApplication`, not rendering callbacks. Views may request operations and
  receive notifications, but must not replace the established worker entry
  points.
- When a UI option crosses into plugin behavior, update the view state/action,
  handler, API call, and plugin/ABI surfaces together.

## Storage view

- Separate `StorageView`.
- Columns are currently `Actions | Size | Plugin | Path`.
- Use side-by-side icon buttons for Import and Delete with tooltips.
- Import loads parsed plugin storage.
- Delete removes parsed storage only, then history; the source remains.
- Size is internal cache size.
- Report missing plugins/files or operation failures through notifications.

## Logs table

- Keep virtualized range loading and merged clipper ranges; do not request every
  row to render.
- Preserve double-buffered visible rows/search state and dispatch UI actions
  instead of mutating asynchronous state directly during rendering.
- The plugin may expose a `Raw Log` column. The view displays it first, followed
  by the optional app-owned index column, then parsed columns.
- Autofit columns after a load, preserve row selection behavior, and copy
  contiguous/multiple selected rows in visible order with `Ctrl/Cmd+C`.
- Global search is column-based and carries ignore-case, regex, and invert
  options through the action payload to plugin search methods. Preserve
  next/previous wrapping and selected-match scrolling.

## Notifications

- Route application and worker messages through
  `BeaverApplication::PushNotification`; renderers consume them through
  `TakeNotifications`.
- Keep the render-time notification lifetime/countdown behavior in `BaseView`.
- Do not present operation success or failure only in logs; user-actionable
  failures should produce a notification.

## UI concurrency

- Worker operations must communicate through existing thread-safe state/queues.
- Do not mutate plugin libraries, plugin instances, or import state from
  render-time threads except through established application entry points.
- Preserve double-buffer sync/reset behavior when switching loaded data.
- Disable operation-conflicting controls while a logs operation is active and
  keep progress rendering in `LogsTableView`.
