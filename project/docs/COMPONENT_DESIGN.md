# Beaver Component Design

## Component boundaries

Beaver is organized around three active source trees:

```text
src/Graphite/       Application framework and rendering infrastructure
src/Beaver/         Desktop application, state, views, and logs-plugin host
src/Plugins/Logs/   Loadable logs-plugin implementations
```

Graphite does not depend on Beaver. Beaver depends on Graphite and on the
plugin-facing API. Logs plugins implement the Beaver API without depending on
the host application. The
[component diagram](COMPONENT_DIAGRAM.puml) shows the target-level
relationships.

## Graphite

### Common

`src/Graphite/Common/` provides process-independent infrastructure:

- synchronization and double-buffered data structures;
- dynamic-library loading;
- unique IDs and thread-safe queues;
- UI helpers, file dialogs, and formatting utilities;
- settings and theme helpers.

### Application and renderer

`src/Graphite/Application/` owns the application loop, window configuration,
view lifecycle, action dispatch, and renderer abstraction. Views derive from
`TView` or `TSoftCloseableView` and receive the host application and shared
`AppState`.

`src/Graphite/Application/src/Renderer/` contains the platform rendering
implementations used by the application framework.

### Logger

`src/Graphite/Logger/` provides scoped, asynchronous logging used by the host,
Graphite, and plugin implementations. Logging is disabled in the release
application through the `GRAPHITE_NO_LOGGER` compile definition.

## Beaver logs-plugin API

`src/Beaver/API/` owns the contract between the host and loadable logs plugins.
The main interface is `IBeaverLogsPlugin`.

The interface includes:

- identity, enable/disable, and plugin-menu lifecycle;
- import and cached-storage operations (`ImportLogs`, `LoadLogs`, `DeleteLogs`);
- storage size/path discovery;
- plugin configuration serialization;
- filtering, column search, and next/previous navigation;
- range-based row and metadata retrieval;
- thread-safe operation progress.

`Private/LogsPluginAPI.hpp` defines the exported C-ABI function table.
`BEAVER_REGISTER_LOGS_PLUGIN` populates that table for a plugin class, while
`LogsPluginAdapter` presents it as `IBeaverLogsPlugin` to the application.

ABI-safe structures contain pointers, spans, scalar values, and function
callbacks rather than STL owning containers. Adapters convert those values to
and from the native C++ types. Any ABI change must update the safe and unsafe
types, C-ABI table, registration macro, host adapter, sentinel plugin, real
plugin implementations, and tests together.

## Beaver application

`src/Beaver/Beaver.cpp` is the composition root. It:

- loads the selected plugin library or falls back to the sentinel plugin;
- creates and registers all application views;
- persists filters, swatches, options, plugin selection, and imported-log
  history below `~/.beaver`;
- schedules import operations on worker threads;
- restores cached parsed storage or imports source files;
- routes reload and delete operations from the Storage view.

An import history entry records the source path, plugin path and display name,
and plugin configuration. This allows the Storage view to reopen an imported
log with the original plugin and settings.

### Application data

`src/Beaver/Data/` contains:

- `AppState`: plugin ownership, view visibility, filters, progress, visible
  rows, search state, and imported-log history;
- filter tabs, filters, conditions, metadata, and color swatches;
- double-buffered state used to isolate UI work from asynchronous updates;
- whole-filter persistence performed by `BeaverApplication`;
- per-tab JSON serialization used by filter-tab import/export.

Filter tab import creates new IDs, replaces an existing tab with the same name,
and returns the imported tab as the active tab.

## Views

The active views are registered in `BeaverApplication::OnInit`:

| View | Responsibility |
|---|---|
| `BaseView` | Notifications and base rendering behavior |
| `DevView` | Logger and development controls |
| `MainMenuView` | Global menu and view visibility |
| `SettingsView` | Plugin, theme, and application settings |
| `AboutView` | Application information |
| `StorageView` | Imported-log history, cached storage size, reload, and deletion |
| `FiltersView` | Tabs, filters, conditions, search/navigation, apply/save, and tab JSON import/export |
| `LogsTableView` | Virtualized table, search, range loading, row selection, and clipboard copy |

`FiltersView` and `LogsTableView` use Graphite dispatchers for UI actions.
Asynchronous operations return updated state on the application buffers; views
consume the synchronized front buffers during rendering.
The standalone `LogsProgressView` remains implemented in the source tree but is
not currently registered; active operation progress is rendered by
`LogsTableView`.

## Logs table workflow

```text
viewport changes
    -> LogsTableView calculates visible ranges
    -> host calls plugin.GetLogs(...)
    -> plugin streams row data and metadata through callbacks
    -> host builds VisibleLogs in the back buffer
    -> buffer swap exposes the rows to rendering
```

Only requested ranges are loaded. The ImGui list clipper limits visible
rendering, while the plugin owns filtering and indexed retrieval.

Rows can be selected and copied as newline-delimited values. The displayed
index column is a Beaver option and is not part of the plugin's column header.

## Filter and search workflow

```text
UI edits tab/filter/condition state
    -> action handler mutates AppState
    -> ApplyFilters sends active and highlight-only filters to the plugin
    -> plugin rebuilds its filtered index
    -> LogsTableView requests the visible ranges
```

Next/previous filter navigation and column text/regex search are delegated to
the plugin. The host stores the selected matching index so the table can scroll
to it on a subsequent frame.

## Storage workflow

The host persists imported-log metadata in its home directory. A plugin owns the
physical parsed storage and reports its path and size. For
`RegexTaggedTextFile`, the storage consists of SQLite shards and a manifest.

- Normal import parses the source and creates or replaces parsed storage.
- Reload opens existing plugin storage without reading the original source.
- Delete calls the plugin's storage deletion method and removes the history
  entry; the source log is not deleted.

## Active logs plugins

### RegexTaggedTextFile

`src/Plugins/Logs/RegexTaggedTextFile/` is the active production plugin. It:

- maps the input file and splits it into work ranges;
- parses regex-tagged fields with RE2 in parallel;
- writes ordered data to sharded SQLite databases;
- supports parallel filtering, navigation, and column search;
- persists a storage manifest and regex/import settings;
- imports and exports plugin configuration as JSON.

### DummyPlugin

`src/Plugins/Logs/DummyPlugin/` is a development plugin that exercises loading
and registration with minimal behavior. The host also has a sentinel plugin for
the case where no plugin is available.

## Change checklist

When a public component changes:

1. Trace its direct dependants and CMake target ownership.
2. Update the declaration, adapters/implementation, registration, and tests.
3. Update source-adjacent PlantUML diagrams for lifecycle or interface changes.
4. Update [LogsPluginsSpecifications.md](LogsPluginsSpecifications.md) for
   logs-plugin behavior and [TESTING.md](TESTING.md) for test workflow changes.
5. Preserve current/archive boundaries; `project/archive/` is historical.
