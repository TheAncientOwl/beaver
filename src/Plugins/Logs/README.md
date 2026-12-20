# Logs Plugins

Logs plugins implement the Beaver logs-plugin API and are registered as
loadable components. The active CMake registrations are:

- `RegexTaggedTextFile/` - regex-tagged text log parsing and SQLite-backed
  sharded storage, filtering, navigation, search, configuration import/export,
  cached reloads, and storage removal.
- `DummyPlugin/` - minimal plugin implementation used for development/testing.

Plugin implementations should be placed beside their CMake target and keep
plugin-specific tests and data formats in the same component. API and ABI
changes belong in `src/Beaver/API/` and must be coordinated across the host,
adapters, implementations, and tests.

`RegexTaggedTextFile` builds as a shared library, is copied to
`~/.beaver/plugins/logs` after a build, and is exposed to the host by
`BEAVER_REGISTER_LOGS_PLUGIN`. Progress values reported by a plugin must be
thread-safe because the UI polls them while import/filter operations run.

See [logs-plugin specifications](../../../project/docs/LogsPluginsSpecifications.md)
for the plugin contract and repository conventions.
