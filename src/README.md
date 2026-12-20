# Source Layout

- `Beaver/` - the desktop application, API consumers, shared application data,
  views, and sentinel plugin implementations.
- `Beaver/API/` - plugin-facing public types, interface definitions, and the
  private ABI adapters used across shared-library boundaries.
- `Graphite/` - application framework, common utilities, logger, settings, and
  renderer infrastructure.
- `Plugins/Logs/` - loadable logs plugins.
- `CMakeLists.txt` - source-component registration.

The logs-plugin boundary is ABI-oriented: public safe types are converted to
and from the C++ interface at the host/plugin boundary. When changing that
boundary, update the API declarations, adapters, implementations, and tests
together.

For architecture, diagrams, and contributor documentation, see
[project/docs](../project/docs/README.md).
