<h1 style="display: flex; align-items: center; gap: 10px; margin: 0;">
  <img src="./assets/icons/beaver.725x725.png" width="40" alt="Beaver Logo">
  Beaver
</h1>

[![License: MIT](https://img.shields.io/badge/License-MIT-purple.svg)](https://github.com/TheAncientOwl/beaver/blob/main/LICENSE)
[![C++23](https://img.shields.io/badge/C++-23-purple.svg)](https://en.cppreference.com/w/cpp/23)
[![Platform](https://img.shields.io/badge/Platform-macOS%20%7C%20Windows%20%7C%20Linux-purple.svg)](https://github.com/TheAncientOwl/beaver)

**Beaver** is a lightning-fast, high-performance cross-platform log viewer built to effortlessly handle and analyze massive log files without breaking a sweat.

Designed with a modular architecture, Beaver separates its rendering interface from its heavy lifting logic through a robust plugin API, ensuring fluid navigation and instant search capabilities even across gigabytes of data.

---

## 📑 Table of Contents

- [Goals](#-goals)
- [Architecture](#️-architecture)
- [Features](#-features)
- [Tech Stack](#️-tech-stack)
- [Plugin Interface Overview](#-plugin-interface-overview)
- [Building & Development](#-building--development)
- [Documentation](#-documentation)
- [License](#-license)
- [Gallery](#-gallery)

---

## 🎯 Goals

Beaver aims to provide:

- **Extreme Performance:** Instant parsing, smooth scrolling, and zero-lag navigation through massive logs.
- **Modularity:** A clean plugin-based separation between the UI application and log processing logic.
- **Cross-Platform Compatibility:** Native performance on macOS, Windows, and Linux.
- **Precision Analysis:** Advanced regex-based structuring, custom filters, and fast highlight/match jumping.

---

## 🏛️ Architecture

Beaver is split into two primary layers:

1. **Beaver App (GUI):** The desktop frontend responsible for rendering the interface, managing view states, and handling user interactions.
2. **Logs Plugins:** Decoupled, high-performance backend libraries responsible for raw log I/O, regex parsing, chunking, filtering, and indexing.

The GUI communicates with the backend entirely through a standardized plugin interface (`IBeaverLogsPlugin`), allowing specialized log formats and parsing pipelines to be integrated seamlessly.

---

## ✨ Features

- **Massive File Handling:** Memory-mapped file I/O paired with 500MB (default) **sqlite3** databases segmentation to process enormous files safely and efficiently.
- **Multithreaded Parsing:** Leverages parallel worker threads and Google's **RE2** regular expression engine to slice and parse log lines concurrently.
- **Structured Table View:** Converts raw text lines into structured, column-aligned data using configurable regular expression captures.
- **Lightning-Fast Navigation:** Instant jump-to-next (`GetNextLog`) and jump-to-prev (`GetPrevLog`) matching across active filters and highlights.
- **Dynamic Chunking:** On-demand range requests (`GetLogs`) for smooth virtualized table rendering.
- **Import Storage:** Persistent log history with on-disk sizes, plugin metadata, and reload/remove actions.
- **Configuration Portability:** Import and export filter tabs and regex-plugin configuration as JSON.
- **Text Export:** Export the currently filtered logs as a plain-text file.
- **Operation Recovery:** Cancel long-running imports, filters, and searches; retry failed
  storage actions; detect changed or missing source logs from Storage.
- **Selection and Copy:** Select contiguous log rows and copy them with `Ctrl/Cmd+C`.
- **All Logs Context:** Keep a virtualized unfiltered log window open and click a filtered
  result to locate it in the original log sequence.
- **Cached Reloads:** Reopen parsed SQLite storage without reparsing the source log.
- **Cross-Platform Desktop App:** Built for native speeds across macOS, Windows, and Linux.

---

## 🛠 Tech Stack

- **C++23** – Core application and high-performance log parsing engine
- **Graphite** – Custom APP framework that uses ImGui (immediate-mode GUI) for rendering
- **Dear ImGui Test Engine** – Optional UI automation and end-to-end smoke testing
- **Google RE2** – Thread-safe, high-performance regular expression matching
- **Google Test (gtest)** – Comprehensive unit and integration testing framework
- **CMake** – Cross-platform build configuration system

---

## 🧩 Plugin Interface Overview

The core log logic revolves around the `IBeaverLogsPlugin` contract. The host owns
the interface, while plugins cross a C-ABI boundary through the
`BEAVER_REGISTER_LOGS_PLUGIN` registration macro. The contract is organized
around four responsibilities:

```cpp
class IBeaverLogsPlugin
{
public:
    virtual ~IBeaverLogsPlugin() = default;

    // Identity and lifecycle
    virtual std::string_view GetDisplayName() const = 0;
    virtual std::string_view GetDirectoryName() const = 0;
    virtual void OnEnable(OnEnableData const& data) = 0;
    virtual void OnDisable(OnDisableData const& data) = 0;
    virtual void RenderMenu() = 0;

    // Import, cached storage, and configuration
    virtual void ImportLogs(std::filesystem::path const& path) = 0;
    virtual bool LoadLogs(std::filesystem::path const& path) = 0;
    virtual bool DeleteLogs(std::filesystem::path const& path) = 0;
    virtual std::uintmax_t GetLogsStorageSize(std::filesystem::path const& path) const = 0;
    virtual std::filesystem::path GetLogsStoragePath(std::filesystem::path const& path) const = 0;
    virtual std::string GetConfiguration() const = 0;
    virtual bool SetConfiguration(std::string_view configuration) = 0;
    virtual void ResetOperationCancellation() = 0;
    virtual void RequestOperationCancellation() = 0;
    virtual bool IsOperationCancellationRequested() const = 0;

    // Filtering, searching, navigation, and range-based row retrieval
    virtual void ApplyFilters(std::span<Filter const> filters,
                              std::span<Filter const> highlight_only) = 0;
    virtual void DisableFilters() = 0;
    virtual std::size_t GetFilterMatchCount(UniqueID const& filter_id) const = 0;
    virtual std::span<ColumnDetails const> GetTableHeader() const = 0;
    virtual std::size_t GetTotalLogs(ELogsScope scope = ELogsScope::Filtered) const = 0;
    virtual void GetLogs(std::span<Range const> ranges,
                         WriteLogRowDataFn write_data,
                         WriteLogRowMetadataFn write_metadata,
                         void* user_data,
                         ELogsScope scope = ELogsScope::Filtered) = 0;

    // Thread-safe operation progress
    virtual std::size_t GetLogsOperationTarget() const = 0;
    virtual ELogsOperationUnit GetLogsOperationUnit() const = 0;
    virtual std::size_t GetLogsOperationProgress() const = 0;
};

BEAVER_REGISTER_LOGS_PLUGIN(MyLogsPlugin);
```

See the authoritative
[`IBeaverLogsPlugin`](src/Beaver/API/include/Beaver/API/LogsPlugin/IBeaverLogsPlugin.hpp)
declaration for navigation/search methods and exact types.

Row metadata includes the original source index so the application can synchronize a
filtered result with the complete **All Logs** view without disabling filters.

## 🚀 Building & Development

### Prerequisites

- A modern C++23 compatible compiler (**Clang** recommended, GCC, or MSVC)
- **CMake** (version 3.25 or higher)

### Setup & Build

Clone the repository and build using CMake. The first configure needs network
access because CMake fetches Abseil, RE2, SQLite, and GoogleTest:

```bash
# Clone the project
git clone --recurse-submodules https://github.com/TheAncientOwl/beaver.git
cd beaver

# Configure the project
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build the application
cmake --build build --config Release
```

The build:

- writes application binaries and plugins under `build/bin/`;
- installs the logs plugin into `~/.beaver/plugins/logs`;
- stores user data under `~/.beaver`;
- registers tests with CTest.

Dear ImGui Test Engine support is opt-in and does not change regular builds:

```bash
cmake -B build-ui -DBEAVER_ENABLE_IMGUI_TEST_ENGINE=ON
cmake --build build-ui
ctest --test-dir build-ui -R BeaverUIAutomation --output-on-failure
```

Run all Beaver UI tests directly with the platform executable and `--ui-tests`,
pass a filter as the next argument, or use `--ui-test-engine` to open the
interactive test-engine windows. The macOS executable is under
`build-ui/bin/beaver.app/Contents/MacOS/beaver`.

Use the repository runner for focused development:

```bash
project/tools/run-tests.sh --configure --no-build --list
project/tools/run-tests.sh -t unit_tests__beaver_application
project/tools/run-tests.sh -t test__beaver_logs_plugin__regex_tagged_text_file
```

## 📚 Documentation

- [Project documentation index](project/docs/README.md)
- [Architecture and component design](project/docs/COMPONENT_DESIGN.md)
- [Component dependency diagram](project/docs/COMPONENT_DIAGRAM.puml)
- [Logs-plugin specifications](project/docs/LogsPluginsSpecifications.md)
- [Testing guide](project/docs/TESTING.md)
- [Project tools](project/tools/README.md)

## 📄 License

Distributed under the [MIT License](https://github.com/TheAncientOwl/beaver/blob/main/LICENSE).
See [LICENSE-THIRD-PARTY.md](https://github.com/TheAncientOwl/beaver/blob/main/LICENSE-THIRD-PARTY.md) for details on third-party libraries and components.

---

## 🖼️ Gallery

Below are a few screenshots showcasing the Beaver workflow, from importing large log files to configuring regex columns and navigating filtered results.

### » App UI

<img alt='beaver-first-view' src="./gallery/0.beaver-first-view.png" width="600">

### » Logs Import & Regex Columns Configurator

- Split raw log lines into clean, structured columns using regular expressions.

<img alt='raw-logs' src="./gallery/1.raw-logs.png" width="600">

<img alt='beaver-logs-menu' src="./gallery/1.1.beaver-logs-menu.png" width="600">

- Import massive log files with progress tracking.

<img alt='beaver-logs-import-select' src="./gallery/1.2.beaver-logs-import-select.png" width="600">
<img alt='beaver-logs-import-progress' src="./gallery/1.3.beaver-logs-import-progress.png" width="600">
<img alt='beaver-logs-begin' src="./gallery/1.4.beaver-logs-begin.png" width="600">
<img alt='beaver-logs-end' src="./gallery/1.5.beaver-logs-end.png" width="600">

### » Advanced Filtering, Highlights & Navigation

- Filter logs dynamically and apply priority color highlighting to crucial log levels.

<img alt='beaver-filtering' src="./gallery/2.1.beaver-filtering.png" width="600">

- Sky's the limit when it comes to highlight colors for foreground/background.

<img alt='beaver-filtering-color-picker' src="./gallery/2.2.beaver-filtering-color-picker.png" width="600">

- Explore structured logs with smooth virtualized scrolling and instant find-next/find-prev navigation.

<img alt='beaver-filtering-next-1' src="./gallery/2.3.beaver-filtering-next-1.png" width="600">
<img alt='beaver-filtering-next-2' src="./gallery/2.4.beaver-filtering-next-2.png" width="600">
<img alt='beaver-filtering-next-3' src="./gallery/2.5.beaver-filtering-next-3.png" width="600">
<img alt='beaver-filtering-next-4' src="./gallery/2.6.beaver-filtering-next-4.png" width="600">
<img alt='beaver-filtering-next-5' src="./gallery/2.7.beaver-filtering-next-5.png" width="600">
