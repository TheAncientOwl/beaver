/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
///
/// @file DummyLogsPlugin.cpp
/// @author Alexandru Delegeanu
/// @version 0.19
/// @brief Implementation of @see DummyLogsPlugin.hpp
///
/// --------------------------------------------------------------------------

#include <algorithm>
#include <filesystem>
#include <random>
#include <regex>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "Beaver/Plugins/Logs/DummyPlugin/DummyLogsPlugin.hpp"
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Common/Utility/TWithFlags.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::DummyLogsPlugin);
USE_LOG_SCOPE(Beaver::Plugins::Logs::DummyLogsPlugin);

BEAVER_REGISTER_LOGS_PLUGIN(Beaver::LogsPlugin::DummyLogsPlugin::DummyLogsPlugin);

namespace Beaver::LogsPlugin::DummyLogsPlugin {

namespace DummyImpl {

struct ComputedCondition
    : Graphite::Common::Utility::TWithFlags<ComputedCondition, Beaver::API::LogsPlugin::EConditionFlag>
{
    using TWithFlags<ComputedCondition, Beaver::API::LogsPlugin::EConditionFlag>::operator[];

    std::size_t column_index{};
    std::variant<std::regex, std::string> condition{};
};

struct ActiveFilter
{
    Beaver::API::LogsPlugin::UniqueID id;
    std::uint8_t priority{};
    std::vector<ComputedCondition> conditions{};
};

inline bool MatchesFilter(ActiveFilter const& filter, std::vector<std::string> const& log)
{
    for (auto const& condition : filter.conditions)
    {
        auto const& target{log[condition.column_index]};
        bool const equals{
            condition[Beaver::API::LogsPlugin::EConditionFlag::IsRegex]
                ? std::regex_match(target, std::get<std::regex>(condition.condition))
                : target == std::get<std::string>(condition.condition)};

        if (condition[Beaver::API::LogsPlugin::EConditionFlag::IsEquals] != equals)
        {
            return false;
        }
    }
    return true;
}

///
/// @note Conversion has to be done because of plugin specific regex implementation
/// TODO: Consider moving this on Beaver side with a callback / template type for regex handling.
///

inline std::vector<ActiveFilter> Convert(std::span<Beaver::API::LogsPlugin::Filter const> filters)
{
    using EConditionFlag = Beaver::API::LogsPlugin::EConditionFlag;

    LOG_INFO("::DummyImpl::Convert(): SIZE: {}", filters.size());

    std::vector<ActiveFilter> out{};
    out.reserve(filters.size());

    for (auto const& filter : filters)
    {
        std::vector<ComputedCondition> out_conditions{};
        out_conditions.reserve(filter.conditions.size());

        for (auto const& condition : filter.conditions)
        {
            auto& out_condition = out_conditions.emplace_back();

            out_condition.column_index = condition.column_index;

            out_condition[EConditionFlag::IsRegex] = condition[EConditionFlag::IsRegex];

            out_condition[EConditionFlag::IsEquals] = condition[EConditionFlag::IsEquals];

            out_condition[EConditionFlag::IsCaseSensitive] =
                condition[EConditionFlag::IsCaseSensitive];

            if (condition[EConditionFlag::IsRegex])
            {
                out_condition.condition = std::regex{condition.data};
            }
            else
            {
                out_condition.condition = condition.data;
            }
        }

        out.emplace_back(filter.id, filter.priority, std::move(out_conditions));
    }

    return out;
}

} // namespace DummyImpl

DummyLogsPlugin::DummyLogsPlugin()
{
    static const std::vector<std::string> levels = {"info", "error", "debug", "trace"};

    static const std::vector<std::string> channels = {
        "Channel1", "Channel2", "Channel3", "Channel4"};

    constexpr std::uint32_t seed = 69420;

    std::mt19937 gen(seed);

    std::uniform_int_distribution<> level_dist(0, static_cast<int>(levels.size() - 1));

    std::uniform_int_distribution<> channel_dist(0, static_cast<int>(channels.size() - 1));

    for (std::size_t i = 0; i < 1000; ++i)
    {
        std::vector<std::string> entry{};

        entry.push_back(std::string("2026-01-01 12:00:") + (i < 10 ? "0" : "") + std::to_string(i));

        auto const channel_idx{static_cast<std::size_t>(std::max(0, channel_dist(gen)))};

        entry.push_back(channels[channel_idx]);

        auto const level_idx{static_cast<std::size_t>(std::max(0, level_dist(gen)))};

        entry.push_back(levels[level_idx]);

        entry.push_back(
            "Dummy log entry number " + std::to_string(i) + " ---------------------------");

        m_logs.push_back(std::move(entry));
        m_filtered_logs.push_back({m_logs.back(), {}});
    }

    DisableFilters();
}

void DummyLogsPlugin::OnEnable(Beaver::API::LogsPlugin::OnEnableData const& /*data*/)
{
    // No action needed for dummy plugin
}

void DummyLogsPlugin::OnDisable(Beaver::API::LogsPlugin::OnDisableData const& /*data*/)
{
    // No action needed for dummy plugin
}

std::string_view DummyLogsPlugin::GetDisplayName() const
{
    return "DummyLogsPlugin";
}

std::string_view DummyLogsPlugin::GetDirectoryName() const
{
    return "DummyLogsPlugin";
}

void DummyLogsPlugin::RenderMenu()
{
    // No UI to render for dummy plugin
}

void DummyLogsPlugin::ImportLogs(std::filesystem::path const& path)
{
    LOG_SCOPE("ImportLogs");

    LOG_INFO("::ImportLogs(): Importing {}", path);
}

bool DummyLogsPlugin::LoadLogs(std::filesystem::path const& /*path*/)
{
    return false;
}

bool DummyLogsPlugin::DeleteLogs(std::filesystem::path const& /*path*/)
{
    return false;
}

std::uintmax_t DummyLogsPlugin::GetLogsStorageSize(std::filesystem::path const& /*path*/) const
{
    return 0;
}

std::filesystem::path DummyLogsPlugin::GetLogsStoragePath(std::filesystem::path const& path) const
{
    return path;
}

std::string DummyLogsPlugin::GetConfiguration() const
{
    return {};
}

bool DummyLogsPlugin::SetConfiguration(std::string_view const /*configuration*/)
{
    return false;
}

void DummyLogsPlugin::ResetOperationCancellation()
{
    m_operation_cancelled.store(false, std::memory_order_relaxed);
}

void DummyLogsPlugin::RequestOperationCancellation()
{
    m_operation_cancelled.store(true, std::memory_order_relaxed);
}

bool DummyLogsPlugin::IsOperationCancellationRequested() const
{
    return m_operation_cancelled.load(std::memory_order_relaxed);
}

void DummyLogsPlugin::ApplyFilters(
    std::span<Beaver::API::LogsPlugin::Filter const> const filters,
    std::span<Beaver::API::LogsPlugin::Filter const> const highlight_only)
{
    LOG_SCOPE("::ApplyFilters()");

    auto const active_filters = DummyImpl::Convert(filters);
    auto const active_highlight_only = DummyImpl::Convert(highlight_only);

    LOG_INFO("::ApplyFilters(): Active filters size: {}", active_filters.size());

    LOG_INFO("::ApplyFilters(): HighlightOnly-Active filters size: {}", active_highlight_only.size());

    m_filter_match_counts.clear();
    for (auto const& log : m_logs)
    {
        for (auto const& filter : active_filters)
        {
            if (DummyImpl::MatchesFilter(filter, log))
            {
                ++m_filter_match_counts[filter.id];
            }
        }
        for (auto const& filter : active_highlight_only)
        {
            if (DummyImpl::MatchesFilter(filter, log))
            {
                ++m_filter_match_counts[filter.id];
            }
        }
    }

    m_filtered_logs.clear();
    m_all_logs_metadata.resize(m_logs.size());
    for (std::size_t index = 0; index < m_all_logs_metadata.size(); ++index)
    {
        m_all_logs_metadata[index] = {.source_index = index};
    }

    std::vector<std::uint8_t> priorities{};

    for (std::size_t source_index = 0; source_index < m_logs.size(); ++source_index)
    {
        if (IsOperationCancellationRequested())
        {
            return;
        }
        auto const& log = m_logs[source_index];
        for (auto const& filter : active_filters)
        {
            bool matches{true};

            for (auto const& condition : filter.conditions)
            {
                auto const& target{log[condition.column_index]};

                bool const equals{
                    condition[Beaver::API::LogsPlugin::EConditionFlag::IsRegex]
                        ? std::regex_match(target, std::get<std::regex>(condition.condition))
                        : target == std::get<std::string>(condition.condition)};

                if (condition[Beaver::API::LogsPlugin::EConditionFlag::IsEquals] != equals)
                {
                    matches = false;
                    break;
                }
            }

            if (matches)
            {
                m_filtered_logs.emplace_back(
                    log,
                    Beaver::API::LogsPlugin::OwningLogRowMetadata{
                        .filter_id = filter.id, .highlight_id = filter.id, .source_index = source_index});
                m_all_logs_metadata[source_index] = m_filtered_logs.back().metadata;

                priorities.push_back(filter.priority);
                break;
            }
        }
    }

    if (active_filters.empty())
    {
        auto match_counts = std::move(m_filter_match_counts);
        DisableFilters();
        m_filter_match_counts = std::move(match_counts);

        priorities.clear();
        priorities.resize(m_filtered_logs.size());

        std::fill(priorities.begin(), priorities.end(), 0);
    }

    std::size_t idx{0};

    for (auto& filtered_log : m_filtered_logs)
    {
        for (auto const& highlight_filter : active_highlight_only)
        {
            if (highlight_filter.priority < priorities[idx])
            {
                continue;
            }

            bool matches{true};

            for (auto const& condition : highlight_filter.conditions)
            {
                auto const& target{filtered_log.data[condition.column_index]};

                bool const equals{
                    condition[Beaver::API::LogsPlugin::EConditionFlag::IsRegex]
                        ? std::regex_match(target, std::get<std::regex>(condition.condition))
                        : target == std::get<std::string>(condition.condition)};

                if (condition[Beaver::API::LogsPlugin::EConditionFlag::IsEquals] != equals)
                {
                    matches = false;
                    break;
                }
            }

            if (matches)
            {
                filtered_log.metadata.highlight_id = highlight_filter.id;
                m_all_logs_metadata[filtered_log.metadata.source_index].highlight_id =
                    highlight_filter.id;
                break;
            }
        }

        ++idx;
    }

    for (std::size_t source_index = 0; source_index < m_logs.size(); ++source_index)
    {
        auto& metadata = m_all_logs_metadata[source_index];
        if (metadata.filter_id != Beaver::API::LogsPlugin::UniqueID::GetDefault())
            continue;

        for (auto const& highlight_filter : active_highlight_only)
        {
            bool matches{true};
            for (auto const& condition : highlight_filter.conditions)
            {
                auto const& target = m_logs[source_index][condition.column_index];
                bool const equals =
                    condition[Beaver::API::LogsPlugin::EConditionFlag::IsRegex]
                        ? std::regex_match(target, std::get<std::regex>(condition.condition))
                        : target == std::get<std::string>(condition.condition);
                if (condition[Beaver::API::LogsPlugin::EConditionFlag::IsEquals] != equals)
                {
                    matches = false;
                    break;
                }
            }
            if (matches)
            {
                metadata.highlight_id = highlight_filter.id;
                break;
            }
        }
    }
}

void DummyLogsPlugin::DisableFilters()
{
    m_filter_match_counts.clear();
    m_filtered_logs.clear();

    m_all_logs_metadata.resize(m_logs.size());
    for (std::size_t source_index = 0; source_index < m_logs.size(); ++source_index)
    {
        auto& metadata = m_all_logs_metadata[source_index];
        metadata = {.source_index = source_index};
        m_filtered_logs.push_back({.data = m_logs[source_index], .metadata = metadata});
    }
}

std::size_t DummyLogsPlugin::GetFilterMatchCount(Beaver::API::LogsPlugin::UniqueID const& filter_id) const
{
    auto const match = m_filter_match_counts.find(filter_id);
    return match == m_filter_match_counts.cend() ? 0 : match->second;
}

std::span<Beaver::API::LogsPlugin::ColumnDetails const> DummyLogsPlugin::GetTableHeader() const
{
    static std::vector<Beaver::API::LogsPlugin::ColumnDetails> s_table_header{
        {Beaver::API::LogsPlugin::UniqueID::Generate(), "Timestamp"},
        {Beaver::API::LogsPlugin::UniqueID::Generate(), "Channel"},
        {Beaver::API::LogsPlugin::UniqueID::Generate(), "Level"},
        {Beaver::API::LogsPlugin::UniqueID::Generate(), "Payload"}};

    return s_table_header;
}

std::size_t DummyLogsPlugin::GetTotalLogs(Beaver::API::LogsPlugin::ELogsScope const scope) const
{
    return scope == Beaver::API::LogsPlugin::ELogsScope::All ? m_logs.size() : m_filtered_logs.size();
}

void DummyLogsPlugin::GetLogs(
    std::span<Beaver::API::LogsPlugin::Range const> const ranges,
    Beaver::API::LogsPlugin::WriteLogRowDataFn write_data,
    Beaver::API::LogsPlugin::WriteLogRowMetadataFn write_metadata,
    void* user_data,
    Beaver::API::LogsPlugin::ELogsScope const scope)
{
    LOG_SCOPE("::GetLogs()");

    for (auto const& range : ranges)
    {
        LOG_TRACE("::GetLogs(): begin {} | end {}", range.begin, range.end);

        bool const all_logs = scope == Beaver::API::LogsPlugin::ELogsScope::All;
        auto const total_logs = all_logs ? m_logs.size() : m_filtered_logs.size();
        if (total_logs == 0 || range.begin >= total_logs)
        {
            LOG_TRACE(
                "::GetLogs(): empty == {} | begin over size == {}",
                total_logs == 0,
                range.begin >= total_logs);

            continue;
        }

        auto const end_idx = std::min(range.end, total_logs);

        for (std::size_t idx = range.begin; idx < end_idx; ++idx)
        {
            auto const* source_data = all_logs ? &m_logs[idx] : &m_filtered_logs[idx].data;
            auto const* source_metadata =
                all_logs ? &m_all_logs_metadata[idx] : &m_filtered_logs[idx].metadata;

            std::vector<Beaver::API::LogsPlugin::LogRowItem> row_data{};
            row_data.reserve(source_data->size());

            for (auto const& value : *source_data)
            {
                row_data.push_back({.data = value.data(), .size = value.size()});
            }

            Beaver::API::LogsPlugin::LogRowData const safe_data{
                .data = row_data.data(), .size = row_data.size()};
            GRAPHITE_ASSERT(write_data != nullptr, "Received nullptr write_data function pointer");
            write_data(user_data, idx, &safe_data);

            auto const metadata{Beaver::API::LogsPlugin::Adapter::MakeMetadata(
                source_metadata->filter_id, source_metadata->highlight_id, source_metadata->source_index)};
            GRAPHITE_ASSERT(
                write_metadata != nullptr, "Received nullptr write_metadata function pointer");
            write_metadata(user_data, idx, &metadata);
        }
    }
}

std::optional<std::size_t> DummyLogsPlugin::GetNextLog(
    Beaver::API::LogsPlugin::UniqueID const& filter_id,
    std::size_t const current_index)
{
    LOG_SCOPE("::GetNextLog()");

    if (m_filtered_logs.empty())
    {
        LOG_INFO("::GetNextLog(): No logs to filter");
        return std::nullopt;
    }

    std::size_t start = current_index + 1;

    if (start >= m_filtered_logs.size())
    {
        start = 0; // Wrap around
    }

    for (std::size_t log_idx = start; log_idx < m_filtered_logs.size(); ++log_idx)
    {
        if (m_filtered_logs[log_idx].metadata.filter_id == filter_id ||
            m_filtered_logs[log_idx].metadata.highlight_id == filter_id)
        {
            return log_idx;
        }
    }

    // wrap around
    for (std::size_t log_idx = 0; log_idx < start; ++log_idx)
    {
        if (m_filtered_logs[log_idx].metadata.filter_id == filter_id ||
            m_filtered_logs[log_idx].metadata.highlight_id == filter_id)
        {
            return log_idx;
        }
    }

    return std::nullopt;
}

std::optional<std::size_t> DummyLogsPlugin::GetPrevLog(
    Beaver::API::LogsPlugin::UniqueID const& filter_id,
    std::size_t const current_index)
{
    LOG_SCOPE("::GetPrevLog()");

    if (m_filtered_logs.empty())
    {
        LOG_INFO("::GetPrevLog(): No logs to filter");
        return std::nullopt;
    }

    std::size_t start;

    if (current_index > 0)
    {
        start = current_index - 1;
    }
    else
    {
        start = m_filtered_logs.size() - 1; // wrap to end
    }

    // backward search
    for (std::size_t log_idx = start + 1; log_idx-- > 0;)
    {
        if (m_filtered_logs[log_idx].metadata.filter_id == filter_id ||
            m_filtered_logs[log_idx].metadata.highlight_id == filter_id)
        {
            return log_idx;
        }
    }

    // wrap around (search from end to original position)
    if (start != m_filtered_logs.size() - 1)
    {
        for (std::size_t log_idx = m_filtered_logs.size(); log_idx-- > start + 1;)
        {
            if (m_filtered_logs[log_idx].metadata.filter_id == filter_id ||
                m_filtered_logs[log_idx].metadata.highlight_id == filter_id)
            {
                return log_idx;
            }
        }
    }

    return std::nullopt;
}

std::optional<std::size_t> DummyLogsPlugin::SearchNextLog(
    Beaver::API::LogsPlugin::UniqueID const& column_id,
    std::string_view const text,
    std::size_t const current_index,
    bool const ignore_case,
    bool const use_regex,
    bool const invert)
{
    auto const header = GetTableHeader();
    auto const column_it = std::find_if(
        header.begin(), header.end(), [&](auto const& column) { return column.id == column_id; });
    if (column_it == header.end() || text.empty() || m_filtered_logs.empty())
    {
        return std::nullopt;
    }

    auto const column_index = static_cast<std::size_t>(std::distance(header.begin(), column_it));
    std::regex regex;
    try
    {
        std::string pattern =
            use_regex ? std::string{text}
                      : std::regex_replace(
                            std::string{text}, std::regex(R"([.^$|()\\[\]{}*+?])"), R"(\$&)");
        auto flags = std::regex_constants::ECMAScript;
        if (ignore_case)
            flags |= std::regex_constants::icase;
        regex = std::regex{pattern, flags};
    }
    catch (std::regex_error const&)
    {
        return std::nullopt;
    }

    auto matches = [&](std::size_t const index) {
        if (column_index >= m_filtered_logs[index].data.size())
        {
            return false;
        }
        bool const matches = std::regex_search(m_filtered_logs[index].data[column_index], regex);
        return matches != invert;
    };

    std::size_t const start = current_index >= m_filtered_logs.size() ? 0 : current_index + 1;
    for (std::size_t index = start; index < m_filtered_logs.size(); ++index)
    {
        if (matches(index))
            return index;
    }
    for (std::size_t index = 0; index < start; ++index)
    {
        if (matches(index))
            return index;
    }
    return std::nullopt;
}

std::optional<std::size_t> DummyLogsPlugin::SearchPrevLog(
    Beaver::API::LogsPlugin::UniqueID const& column_id,
    std::string_view const text,
    std::size_t const current_index,
    bool const ignore_case,
    bool const use_regex,
    bool const invert)
{
    auto const header = GetTableHeader();
    auto const column_it = std::find_if(
        header.begin(), header.end(), [&](auto const& column) { return column.id == column_id; });
    if (column_it == header.end() || text.empty() || m_filtered_logs.empty())
    {
        return std::nullopt;
    }

    auto const column_index = static_cast<std::size_t>(std::distance(header.begin(), column_it));
    std::regex regex;
    try
    {
        std::string pattern =
            use_regex ? std::string{text}
                      : std::regex_replace(
                            std::string{text}, std::regex(R"([.^$|()\\[\]{}*+?])"), R"(\$&)");
        auto flags = std::regex_constants::ECMAScript;
        if (ignore_case)
            flags |= std::regex_constants::icase;
        regex = std::regex{pattern, flags};
    }
    catch (std::regex_error const&)
    {
        return std::nullopt;
    }

    auto matches = [&](std::size_t const index) {
        bool const matches = column_index < m_filtered_logs[index].data.size() &&
                             std::regex_search(m_filtered_logs[index].data[column_index], regex);
        return matches != invert;
    };

    auto const end = std::min(current_index, m_filtered_logs.size());
    for (std::size_t index = end; index > 0; --index)
    {
        if (matches(index - 1))
            return index - 1;
    }
    for (std::size_t index = m_filtered_logs.size(); index > end; --index)
    {
        if (matches(index - 1))
            return index - 1;
    }
    return std::nullopt;
}

std::size_t DummyLogsPlugin::GetLogsOperationTarget() const
{
    return 0;
}

std::size_t DummyLogsPlugin::GetLogsOperationProgress() const
{
    return 0;
}

Beaver::API::LogsPlugin::ELogsOperationUnit DummyLogsPlugin::GetLogsOperationUnit() const
{
    return Beaver::API::LogsPlugin::ELogsOperationUnit::Logs;
}

} // namespace Beaver::LogsPlugin::DummyLogsPlugin
