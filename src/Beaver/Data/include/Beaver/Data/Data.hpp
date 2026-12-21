/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Data.hpp
/// @author Alexandru Delegeanu
/// @version 0.19
/// @brief General data.
///

#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <ostream>
#include <span>
#include <string>
#include <vector>

#include "Beaver/API/LogsPlugin/Private/ABI/Unsafe.hpp"
#include "Graphite/Common/DataStructures/TDoubleBuffer.hpp"
#include "Graphite/Common/Utility/TWithFlags.hpp"
#include "Graphite/Common/Utility/UniqueID.hpp"

namespace Beaver::Application::Data {

namespace Filters {

// clang-format off
enum class EConditionFlag : std::uint8_t
{
    None            = 0,      // 00000000
    IsRegex         = 1 << 0, // 00000001
    IsEquals        = 1 << 1, // 00000010
    IsCaseSensitive = 1 << 2, // 00000100
};
// clang-format on

struct Condition : public Graphite::Common::Utility::TWithFlags<Condition, EConditionFlag>
{
    using Ptr = std::shared_ptr<Condition>;

    Graphite::Common::Utility::UniqueID id{};
    Graphite::Common::Utility::UniqueID over_column_id{};
    std::string over_column_display_name{};
    std::string data{};
};

// clang-format off
enum class EFilterFlag : std::uint8_t
{
    None            = 0,      // 00000000
    IsActive        = 1 << 0, // 00000001
    IsHighlightOnly = 1 << 1, // 00000010
    IsCollapsed     = 1 << 2, // 00000100
};
// clang-format on

struct Filter : public Graphite::Common::Utility::TWithFlags<Filter, EFilterFlag>
{
    using Ptr = std::shared_ptr<Filter>;

    Graphite::Common::Utility::UniqueID id{};
    std::string name{};
    Graphite::Common::DataStructures::TCopyDoubleBuffer<std::vector<Condition::Ptr>> conditions{};
    Beaver::API::LogsPlugin::Private::ABI::Unsafe::Highlight colors{};
    std::uint8_t priority{};
};

// clang-format off
enum class ETabFlag : std::uint8_t
{
    None     = 0,     // 00000000
    IsActive = 1 << 0 // 00000001
};
// clang-format on

struct Tab : public Graphite::Common::Utility::TWithFlags<Tab, ETabFlag>
{
    using Ptr = std::shared_ptr<Tab>;

    Graphite::Common::Utility::UniqueID id{};
    std::string name{};
    Graphite::Common::DataStructures::TCopyDoubleBuffer<std::vector<Filter::Ptr>> filters{};
    std::string imgui_id{};

    void UpdateImGuiID();
};

// clang-format off
enum class EFiltersMetadataFlag : std::uint8_t {
    None        = 0,      // 00000000
    Applied     = 1 << 0, // 00000001
    SavedToDisk = 1 << 1, // 00000010
};
// clang-format on

struct FiltersGeneralMetadata
    : Graphite::Common::Utility::TWithFlags<FiltersGeneralMetadata, EFiltersMetadataFlag>
{
};

} // namespace Filters

namespace Logs {

std::string JoinLogRow(std::size_t row_index, std::span<std::string const> fields, bool const include_index);
void WriteTextExportRow(
    std::ostream& output,
    std::span<Beaver::API::LogsPlugin::Private::ABI::Safe::StringView const> values,
    std::optional<std::size_t> raw_log_column);

struct VisibleLogs
{
    Beaver::API::LogsPlugin::Private::ABI::Unsafe::IndexToLogRowMap logs{};
};

struct ImportedLog
{
    std::filesystem::path path{};
    std::filesystem::path plugin_path{};
    std::filesystem::path storage_path{};
    std::string plugin_display_name{};
    std::string plugin_directory_name{};
    std::string plugin_configuration{};
    std::uintmax_t source_size{};
    std::int64_t source_last_write_time{};
};

enum class ESourceFileStatus : std::uint8_t
{
    Available = 0,
    Missing = 1,
    Changed = 2,
    Unknown = 3
};

void CaptureSourceFileMetadata(ImportedLog& log);
ESourceFileStatus GetSourceFileStatus(ImportedLog const& log);

void UpsertImportedLog(std::vector<ImportedLog>& logs, ImportedLog log);
bool RemoveImportedLog(std::vector<ImportedLog>& logs, std::filesystem::path const& path);

struct SharedFilterMetadata
{
    Beaver::API::LogsPlugin::Private::ABI::Unsafe::Highlight colors{
        Beaver::API::LogsPlugin::Private::ABI::Unsafe::Highlight{
            .foreground = {1.0f, 1.0f, 1.0f, 1.0f},
            .background = {0.0f, 0.0f, 0.0f, 0.0f}}};
};

struct SearchedLog
{
    std::optional<std::size_t> index{std::nullopt};
};

struct LocatedLog
{
    std::optional<std::size_t> index{std::nullopt};
    std::uint64_t request_id{};
};

}; // namespace Logs

} // namespace Beaver::Application::Data
