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
- **Cross-Platform Desktop App:** Built for native speeds across macOS, Windows, and Linux.

---

## 🛠 Tech Stack

- **C++23** – Core application and high-performance log parsing engine
- **Graphite** – Custom APP framework that uses ImGui (immediate-mode GUI) for rendering
- **Google RE2** – Thread-safe, high-performance regular expression matching
- **Google Test (gtest)** – Comprehensive unit and integration testing framework
- **CMake** – Cross-platform build configuration system

---

## 🧩 Plugin Interface Overview

The core log logic revolves around the `IBeaverLogsPlugin` contract, which handles the lifecycle of log operations:

```cpp
namespace Beaver::API::LogsPlugin {

class IBeaverLogsPlugin
{
public:
    virtual std::string_view GetDisplayName() const = 0;
    virtual std::string_view GetDirectoryName() const = 0;

    virtual void OnEnable(Beaver::API::LogsPlugin::Data::OnEnableData const& data) = 0;
    virtual void OnDisable(Beaver::API::LogsPlugin::Data::OnDisableData const& data) = 0;

    virtual void RenderMenu() = 0;

    virtual void ImportLogs(std::filesystem::path const& path) = 0;

    /**
     * @brief Get the next log index relative to current item.
     *
     * @param filter_id the filter to search within.
     * @param current_index current selected log index (0 if no item selected).
     */
    virtual std::optional<std::size_t> GetNextLog(
        Graphite::Common::Utility::UniqueID const& filter_id,
        std::size_t const current_index = 0) = 0;

    /**
     * @brief Get the previous log index relative to current item.
     *
     * @param filter_id the filter to search within.
     * @param current_index current selected log index (0 if no item selected).
     */
    virtual std::optional<std::size_t> GetPrevLog(
        Graphite::Common::Utility::UniqueID const& filter_id,
        std::size_t const current_index = 0) = 0;

    /**
     * @brief Find the next row matching text or a regex in a parsed column.
     *
     * @param column_id identifier of the parsed column to search.
     * @param text RE2-compatible regex to find.
     * @param current_index current selected log index.
     */
    virtual std::optional<std::size_t> SearchNextLog(
        Graphite::Common::Utility::UniqueID const& column_id,
        std::string_view text,
        std::size_t const current_index = 0,
        bool const ignore_case = true,
        bool const regex = true) = 0;

    virtual std::optional<std::size_t> SearchPrevLog(
        Graphite::Common::Utility::UniqueID const& column_id,
        std::string_view text,
        std::size_t const current_index = 0,
        bool const ignore_case = true,
        bool const regex = true) = 0;

    /**
     * @brief Apply given filters.
     *
     * @param filters what logs are shown.
     * @param highlight_only override of @param filters for the colors.
     */
    virtual void ApplyFilters(
        std::span<Beaver::API::LogsPlugin::Filter const> const filters,
        std::span<Beaver::API::LogsPlugin::Filter const> const highlight_only) = 0;

    /**
     * @brief This should mark the filters as disabled.
     */
    virtual void DisableFilters() = 0;

    /**
     * @brief Get the Table Header.
     */
    virtual std::span<Beaver::API::LogsPlugin::ColumnDetails const> GetTableHeader() const = 0;

    /**
     * @brief Get the Total Filtered Logs.
     */
    virtual std::size_t GetTotalLogs() const = 0;

    /**
     * @brief Request logs.
     *
     * @param ranges list of reequested chunks {begin inclusive, end exclusive}.
     * @param out_logs map<index, row> to be updated.
     *
     */
    virtual void GetLogs(
        std::span<Beaver::API::LogsPlugin::Range const> const ranges,
        Beaver::API::LogsPlugin::WriteLogRowDataFn write_data,
        Beaver::API::LogsPlugin::WriteLogRowMetadataFn write_metadata,
        void* user_data) = 0;

    /**
     * @brief Helper function to tell the total of logs in import file
     * @note Should be thread safe
     */
    virtual std::size_t GetLogsOperationTarget() const = 0;

    /**
     * @brief Helper function to tell the unit in wwhich logs operation progress is measured
     * @note Should be thread safe
     */
    virtual Beaver::API::LogsPlugin::Data::ELogsOperationUnit GetLogsOperationUnit() const = 0;

    /**
     * @brief Helper function to track how many logs were processed at call time
     * @note Should be thread safe
     */
    virtual std::size_t GetLogsOperationProgress() const = 0;

    virtual ~IBeaverLogsPlugin() = default;
};

} // namespace Beaver::API::LogsPlugin

BEAVER_REGISTER_LOGS_PLUGIN(MyLogsPlugin);

extern "C" GRAPHITE_EXPORT void CreateBeaverLogsPluginAPI(
    Beaver::API::LogsPlugin::Private::LogsPluginAPI* out_api);
```

## 🚀 Building & Development

### Prerequisites

- A modern C++23 compatible compiler (**Clang** recommended, GCC, or MSVC)
- **CMake** (version 3.25 or higher)

### Setup & Build

Clone the repository and build using CMake:

```bash
# Clone the project
git clone --recurse-submodules https://github.com/TheAncientOwl/beaver.git
cd beaver

# Configure the project
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build the application
cmake --build build --config Release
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
