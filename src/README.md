# Source Layout

- `Beaver/` - the desktop application, API consumers, shared application data,
  views, and sentinel plugin implementations.
- `Beaver/API/` - plugin-facing types, `IBeaverLogsPlugin`, ABI-safe structures,
  adapters, plugin loading, and registration.
- `Beaver/Data/` - application state, filter data, serialization, and log history.
- `Beaver/Views/` - logs, filters, progress, storage, settings, developer, and
  About views.
- `Graphite/` - application framework, common utilities, logger, settings, and
  renderer infrastructure.
- `Plugins/Logs/` - loadable logs plugins.
- `CMakeLists.txt` - source-component registration.

The logs-plugin boundary is ABI-oriented: public safe types are converted to
and from the C++ interface at the host/plugin boundary. When changing that
boundary, update the API declarations, adapters, implementations, and tests
together.

The active application persists user-owned data below `~/.beaver`. Parsed log
storage is plugin-owned and may be reloaded or deleted without removing the
source log.

For architecture, diagrams, and contributor documentation, see
[project/docs](../project/docs/README.md).
