# Beaver Project Documentation

This directory contains the architectural and maintenance documentation for
Beaver. Start with [README.md](README.md) for a documentation index.

## Core documents

- [COMPONENT_DESIGN.md](COMPONENT_DESIGN.md) - component responsibilities,
  dependencies, and design notes.
- [COMPONENT_DIAGRAM.puml](COMPONENT_DIAGRAM.puml) - PlantUML component
  dependency diagram.
- [LogsPluginsSpecifications.md](LogsPluginsSpecifications.md) - logs-plugin
  interfaces and plugin conventions.
- [TESTING.md](TESTING.md) - CMake, CTest, and repository test-runner usage.

## Source-layout documentation

Source-adjacent diagrams are stored under `docs/` directories in the relevant
source components:

| Area | Location | Diagram types |
|---|---|---|
| Beaver API | `src/Beaver/API/docs/` | code, interface, state |
| Beaver application data | `src/Beaver/Data/docs/` | code, interface, state |
| Beaver views | `src/Beaver/Views/docs/` | code, interface, state |
| Graphite application | `src/Graphite/Application/docs/` | code, interface, state |
| Graphite common | `src/Graphite/Common/docs/` | code, interface, state |
| Graphite logger | `src/Graphite/Logger/docs/` | code, interface, state |
| Renderer | `src/Graphite/Application/src/Renderer/docs/` | code, interface, state |

The checked-in diagram files use the `.puml` extension. They describe specific
components and may require updating when interfaces or ownership change.
The more detailed diagrams under `src/Beaver/Views/docs/` cover the
base/menu layer, filters, logs view, and development layer.

## Architecture at a glance

- `src/Beaver/` contains the application, application state, API consumers,
  views, and sentinel plugins.
- `src/Beaver/API/` contains the plugin-facing C++ API and ABI boundary.
- `src/Graphite/` contains application infrastructure, common utilities,
  logging, settings, and rendering.
- `src/Plugins/Logs/` contains loadable logs plugins. The active CMake
  registrations are `RegexTaggedTextFile` and `DummyPlugin`.
- `project/tools/` contains repository maintenance and test scripts.
- `~/.beaver/` contains user filters, options, swatches, plugin selection,
  imported-log history, and parsed plugin storage installed below
  `plugins/logs/`.

The Beaver application uses Graphite to run the UI and loads logs implementations
through the logs-plugin ABI. Shared ABI types are adapted at the boundary;
plugins should not assume host application types are stable across a
shared-library boundary.

## Diagram tooling

PlantUML source can be rendered with a local PlantUML installation or a
compatible editor extension. For example:

```sh
plantuml project/docs/COMPONENT_DIAGRAM.puml -o .
```

When a diagram is not provided by the local PlantUML tooling, use the editor
extension or another PlantUML renderer rather than editing generated output
into source control manually.

## Documentation conventions

- Keep names in code and documentation synchronized; use Beaver, Graphite,
  and the exact C++ type names.
- Use repository-relative paths.
- Update source-adjacent diagrams when public interfaces, component
  responsibilities, or primary data flow changes.
- Avoid documenting generated `build/` output or vendored dependency internals.
- For ABI changes, update the API documentation and every implementation,
  adapter, and test affected by the boundary together.
