/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file ApplyFilters.cpp
/// @author Alexandru Delegeanu
/// @version 9.7
/// @brief Implementation @see RegexTaggedTextFile.hpp
///

#include <algorithm>
#include <cctype>
#include <future>
#include <memory>
#include <re2/re2.h>
#include <string>
#include <string_view>
#include <variant>

#include "Beaver/Plugins/Logs/RegexTaggedTextFile/RegexTaggedTextFile.hpp"
#include "Graphite/Common/UI/ImGuiHelpers.hpp"
#include "Graphite/Logger.hpp"

DEFINE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile::ApplyFilters);
USE_LOG_SCOPE(Beaver::Plugins::Logs::RegexTaggedTextFile::ApplyFilters);

namespace Beaver::Plugins::Logs::RegexTaggedTextFile {

namespace FilterImpl {

using EConditionFlag = Beaver::API::LogsPlugin::EConditionFlag;

inline std::string Lowercase(std::string_view value)
{
    std::string out{value};
    for (auto& character : out)
    {
        character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    }
    return out;
}

inline bool equalsIgnoreCase(std::string_view const str, std::string_view const str_lowercase)
{
    if (str.size() != str_lowercase.size())
    {
        return false;
    }

    for (std::size_t index{0}; index < str.size(); ++index)
    {
        if (std::tolower(static_cast<unsigned char>(str[index])) !=
            static_cast<unsigned char>(str_lowercase[index]))
        {
            return false;
        }
    }
    return true;
}

struct ComputedCondition : Graphite::Common::Utility::TWithFlags<ComputedCondition, EConditionFlag>
{
    using TWithFlags<ComputedCondition, EConditionFlag>::operator[];

    std::size_t column_index{};
    std::variant<std::unique_ptr<re2::RE2>, std::string> condition{};
};

struct ActiveFilter
{
    Beaver::API::LogsPlugin::UniqueID id;
    std::uint8_t priority{};
    std::vector<ComputedCondition> conditions{};
};

inline std::size_t EvaluationCost(ComputedCondition const& condition)
{
    if (condition[EConditionFlag::IsRegex])
    {
        return 2;
    }
    return condition[EConditionFlag::IsCaseSensitive] ? 0 : 1;
}

inline bool MatchesCondition(ComputedCondition const& condition, std::string_view target)
{
    bool equals = false;

    if (condition[EConditionFlag::IsRegex])
    {
        auto const* re = std::get_if<std::unique_ptr<re2::RE2>>(&condition.condition);
        if (re && *re && (*re)->ok())
        {
            equals = re2::RE2::FullMatch(re2::StringPiece(target.data(), target.size()), **re);
        }
    }
    else
    {
        auto const* str = std::get_if<std::string>(&condition.condition);
        if (str)
        {
            equals = condition[EConditionFlag::IsCaseSensitive] ? (target == *str)
                                                                : equalsIgnoreCase(target, *str);
        }
    }

    return condition[EConditionFlag::IsEquals] == equals;
}

inline bool MatchesFilter(ActiveFilter const& filter, std::vector<std::string_view> const& row)
{
    for (auto const& condition : filter.conditions)
    {
        if (condition.column_index >= row.size())
        {
            return false;
        }

        if (!MatchesCondition(condition, row[condition.column_index]))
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
inline std::vector<ActiveFilter> Convert(std::span<Beaver::API::LogsPlugin::Filter const> const filters)
{
    LOG_SCOPE("::Convert()");
    LOG_INFO("::FilterImpl::Convert(): SIZE: {}", filters.size());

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
                re2::RE2::Options options;
                options.set_case_sensitive(condition[EConditionFlag::IsCaseSensitive]);

                auto re = std::make_unique<re2::RE2>(condition.data, options);
                if (!re->ok())
                {
                    LOG_ERROR(
                        "::FilterImpl::Convert(): Invalid RE2 pattern '{}': {}",
                        condition.data,
                        re->error());
                }
                out_condition.condition = std::move(re);
            }
            else
            {
                out_condition.condition = condition[EConditionFlag::IsCaseSensitive]
                                              ? condition.data
                                              : Lowercase(condition.data);
            }
        }

        std::stable_sort(
            out_conditions.begin(),
            out_conditions.end(),
            [](ComputedCondition const& lhs, ComputedCondition const& rhs) {
                return EvaluationCost(lhs) < EvaluationCost(rhs);
            });

        out.emplace_back(filter.id, filter.priority, std::move(out_conditions));
    }

    return out;
}

} // namespace FilterImpl

void RegexTaggedTextFile::ApplyFilters(
    std::span<Beaver::API::LogsPlugin::Filter const> const _filters,
    std::span<Beaver::API::LogsPlugin::Filter const> const _highlight_only)
{
    LOG_SCOPE("::ApplyFilters()");

    auto const filters = FilterImpl::Convert(_filters);
    auto const highlight_only = FilterImpl::Convert(_highlight_only);
    LOG_INFO("::ApplyFilters(): Active filters size: {}", filters.size());
    LOG_INFO("::ApplyFilters(): HighlightOnly-Active filters size: {}", highlight_only.size());

    if (m_sqlite_storages.empty())
    {
        LOG_INFO("::ApplyFilters(): No logs were imported, stopping execution");
        return;
    }

    m_logs_operation_target = m_total_logs_imported;
    m_logs_operation_progress = 0;

    {
        LOG_SCOPE("::ApplyFilters(): filtering");

        using FilteredLogs = std::vector<Data::FilteredLog>;
        using HighlightedLogs = std::vector<std::pair<std::size_t, Beaver::API::LogsPlugin::UniqueID>>;
        using FilterResult = std::tuple<bool, FilteredLogs, HighlightedLogs>;
        std::vector<std::future<FilterResult>> filter_tasks{};
        filter_tasks.reserve(m_sqlite_storages.size());

        for (auto const& storage : m_sqlite_storages)
        {
            filter_tasks.emplace_back(
                std::async(
                    std::launch::async,
                    [this, storage = storage.get(), &filters, &highlight_only]() -> FilterResult {
                        LOG_SCOPE("::ApplyFilters::Thread::{}()", std::this_thread::get_id());
                        FilteredLogs filtered_logs;
                        HighlightedLogs highlighted_logs;
                        bool const completed = storage->ReadRowsViews(
                            [this, &filters, &highlight_only, &filtered_logs, &highlighted_logs](
                                std::size_t const log_id, std::vector<std::string_view> const& row) {
                                m_logs_operation_progress.fetch_add(1, std::memory_order_relaxed);

                                Beaver::API::LogsPlugin::UniqueID highlight_id{
                                    Beaver::API::LogsPlugin::UniqueID::GetDefault()};
                                std::uint8_t highlight_priority{};
                                bool has_highlight{false};

                                for (auto const& highlight_filter : highlight_only)
                                {
                                    if (FilterImpl::MatchesFilter(highlight_filter, row))
                                    {
                                        highlight_id = highlight_filter.id;
                                        highlight_priority = highlight_filter.priority;
                                        has_highlight = true;
                                        break;
                                    }
                                }

                                bool matched_filter{false};
                                for (auto const& filter : filters)
                                {
                                    if (FilterImpl::MatchesFilter(filter, row))
                                    {
                                        if (!has_highlight || filter.priority >= highlight_priority)
                                            highlight_id = filter.id;

                                        filtered_logs.emplace_back(log_id, filter.id, highlight_id);
                                        matched_filter = true;
                                        break;
                                    }
                                }

                                if (!matched_filter && has_highlight)
                                {
                                    highlighted_logs.emplace_back(log_id, highlight_id);
                                }

                                if (filters.empty())
                                {
                                    filtered_logs.emplace_back(
                                        log_id,
                                        Beaver::API::LogsPlugin::UniqueID::GetDefault(),
                                        highlight_id);
                                }
                                return true;
                            });
                        return {completed, std::move(filtered_logs), std::move(highlighted_logs)};
                    }));
        }

        FilteredLogs filtered_logs{};
        m_highlight_only_by_log_id.clear();
        for (auto& filter_task : filter_tasks)
        {
            auto [completed, storage_logs, storage_highlights] = filter_task.get();
            if (!completed)
            {
                m_logs_operation_progress = 0;
                m_logs_operation_target = 0;
                return;
            }
            filtered_logs.insert(
                filtered_logs.end(),
                std::make_move_iterator(storage_logs.begin()),
                std::make_move_iterator(storage_logs.end()));
            for (auto& [log_id, highlight_id] : storage_highlights)
            {
                m_highlight_only_by_log_id.emplace(log_id, std::move(highlight_id));
            }
        }
        m_filtered_logs = std::move(filtered_logs);
    }

    LOG_INFO("::ApplyFilters(): Total filtered logs: {}", m_filtered_logs.size());

    m_logs_operation_progress = 0;
    m_logs_operation_target = 0;
}

} // namespace Beaver::Plugins::Logs::RegexTaggedTextFile
