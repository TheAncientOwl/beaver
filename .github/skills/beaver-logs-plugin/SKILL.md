---
name: beaver-logs-plugin
description: Beaver logs-plugin ABI, storage, cache, lifecycle, configuration, and plugin test workflow.
---

# Beaver logs plugin

Load with `beaver-cpp-development` for logs-plugin work.

## Gate

1. Identify the active plugin: `RegexTaggedTextFile`, `DummyPlugin`, or other.
2. Decide shared API/adapter versus plugin-only ownership.
3. Read parent/plugin CMake, interface, implementation, registration, and tests
   together.
4. Preserve RE2, mmap, worker threads, SQLite, indexing, ABI, and dynamic-library
   lifetime.

## ABI

- Update `IBeaverLogsPlugin`, safe/unsafe ABI types, `LogsPluginAPI`,
  `LogsPluginAdapter`, the registration macro, Sentinel, Dummy,
  RegexTaggedTextFile, the testing toolkit, and consumers together.
- Keep new interface methods pure virtual. Implement unsupported behavior
  explicitly in Dummy/Sentinel; do not use interface defaults.
- Preserve lifecycle, output paths, plugin directory names, and serialization
  unless a coordinated migration is required.
- Treat global-search options as end-to-end API state. If a flag or argument
  changes, trace `LogsTableView` action payloads and handlers through the
  native interface, C-ABI table, adapter, macro, testing toolkit, Dummy/Sentinel,
  and the real plugin.
- Search operations currently accept column ID, pattern, current index,
  ignore-case, regex, and invert flags. Verify wrap/next/previous semantics and
  plugin test behavior for every option affected by a change.

## RegexTaggedTextFile cache

- Parsed storage is internal plugin-owned data. Never delete the source log.
- Delete/size operations target `<source filename>.db`, not the source.
- Cached load must not mmap/reparse and must work without the source.
- Preserve `dbN.sqlite` names and IDs of
  `N * 1'000'000'000'000ULL`.
- Persist manifest headers, shard files, offsets, counts, and configuration.
- Missing manifest: discover sorted shards, reconstruct metadata, then write a
  manifest.
- SQLite display names differ from stored fields: select `field_<column ID>`.
- Read-only reopen must introspect fields/count/max ID and rebuild filtered
  indexes. Test actual row text, not only counts.

## Configuration

- Snapshot configuration at successful import time in history/manifest.
- Cached load temporarily applies the snapshot, then restores the current
  configuration on success or failure.
- Capture the authoritative double-buffer state and test round trips.
- Keep host history metadata, plugin manifest metadata, and plugin-reported
  storage paths aligned during reload/delete.

## Tests

Prefer:

```sh
project/tools/run-tests.sh -t test__beaver_logs_plugin__regex_tagged_text_file <name>
project/tools/run-tests.sh -t unit_tests__beaver_logs_plugin__regex_tagged_text_file_sqlite_storage <name>
```

The integration suite uses `LogsPluginTestingToolkit` to exercise the common
wrapper contract. Build the host/API and plugin targets when the ABI changes,
and add tests for adapters and consumers in addition to plugin internals. Use
`--no-build --list` to verify discovered CTest names before selecting one.
