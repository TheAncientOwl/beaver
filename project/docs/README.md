# Beaver Documentation

Start here for repository architecture and contributor reference material.

## Project documentation

- [Documentation guide](DOCUMENTATION.md)
- [Component detailed design](COMPONENT_DESIGN.md)
- [Component dependency diagram](COMPONENT_DIAGRAM.puml)
- [Logs plugins specifications](LogsPluginsSpecifications.md)
- [Testing](TESTING.md)

## Repository entry points

- [Repository README](../../README.md)
- [Project tools](../tools/README.md)
- [CMake configuration](../../CMakeLists.txt)
- [Source tree](../../src/)

## Plugins

The active logs-plugin CMake registrations are in
[`src/Plugins/Logs/CMakeLists.txt`](../../src/Plugins/Logs/CMakeLists.txt).
Plugin-specific documentation and tests should live beside the owning plugin.
