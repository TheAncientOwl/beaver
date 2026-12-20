# Logs Plugins

Logs plugins implement the Beaver logs-plugin API and are registered as
loadable components. The active CMake registrations are:

- `RegexTaggedTextFile/` - regex-tagged text log parsing and SQLite-backed
  storage.
- `DummyPlugin/` - minimal plugin implementation used for development/testing.

Plugin implementations should be placed beside their CMake target and keep
plugin-specific tests and data formats in the same component. API and ABI
changes belong in `src/Beaver/API/` and must be coordinated across the host,
adapters, implementations, and tests.

See [logs-plugin specifications](../../../project/docs/LogsPluginsSpecifications.md)
for the plugin contract and repository conventions.
