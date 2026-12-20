/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file FiltersSerialization.cpp
/// @author Alexandru Delegeanu
/// @version 0.1
/// @brief Implementation of filter tab serialization.
///

#include "Beaver/Data/FiltersSerialization.hpp"

#include <stdexcept>

namespace Beaver::Application::Data::Filters {

nlohmann::json SerializeTab(Tab const& tab)
{
    nlohmann::json filters = nlohmann::json::array();
    for (auto const& filter : tab.filters.GetFront())
    {
        nlohmann::json conditions = nlohmann::json::array();
        for (auto const& condition : filter->conditions.GetFront())
        {
            conditions.push_back(
                {{"over_column_id", condition->over_column_id.ToString()},
                 {"over_column_display_name", condition->over_column_display_name},
                 {"data", condition->data},
                 {"is_regex", static_cast<bool>((*condition)[EConditionFlag::IsRegex])},
                 {"is_equals", static_cast<bool>((*condition)[EConditionFlag::IsEquals])},
                 {"is_case_sensitive",
                  static_cast<bool>((*condition)[EConditionFlag::IsCaseSensitive])}});
        }

        filters.push_back(
            {{"name", filter->name},
             {"priority", filter->priority},
             {"is_active", static_cast<bool>((*filter)[EFilterFlag::IsActive])},
             {"is_highlight_only", static_cast<bool>((*filter)[EFilterFlag::IsHighlightOnly])},
             {"is_collapsed", static_cast<bool>((*filter)[EFilterFlag::IsCollapsed])},
             {"foreground",
              {{"x", filter->colors.foreground.x},
               {"y", filter->colors.foreground.y},
               {"z", filter->colors.foreground.z},
               {"w", filter->colors.foreground.w}}},
             {"background",
              {{"x", filter->colors.background.x},
               {"y", filter->colors.background.y},
               {"z", filter->colors.background.z},
               {"w", filter->colors.background.w}}},
             {"conditions", std::move(conditions)}});
    }

    return {
        {"name", tab.name},
        {"is_active", static_cast<bool>(tab[ETabFlag::IsActive])},
        {"filters", std::move(filters)}};
}

Tab::Ptr DeserializeTab(nlohmann::json const& json)
{
    if (!json.is_object())
    {
        throw std::invalid_argument("filter tab configuration must be a JSON object");
    }

    auto tab = std::make_shared<Tab>();
    tab->id = Graphite::Common::Utility::UniqueID::Generate();
    tab->name = json.at("name").get<std::string>();
    (*tab)[ETabFlag::IsActive] = json.at("is_active").get<bool>();

    auto const& filters_json = json.at("filters");
    if (!filters_json.is_array())
    {
        throw std::invalid_argument("'filters' must be an array");
    }

    std::vector<Filter::Ptr> filters{};
    for (auto const& filter_json : filters_json)
    {
        auto filter = std::make_shared<Filter>();
        filter->id = Graphite::Common::Utility::UniqueID::Generate();
        filter->name = filter_json.at("name").get<std::string>();
        filter->priority = static_cast<std::uint8_t>(filter_json.at("priority").get<int>());
        (*filter)[EFilterFlag::IsActive] = filter_json.at("is_active").get<bool>();
        (*filter)[EFilterFlag::IsHighlightOnly] = filter_json.at("is_highlight_only").get<bool>();
        (*filter)[EFilterFlag::IsCollapsed] = filter_json.at("is_collapsed").get<bool>();

        auto const& foreground = filter_json.at("foreground");
        filter->colors.foreground = {
            foreground.at("x").get<float>(),
            foreground.at("y").get<float>(),
            foreground.at("z").get<float>(),
            foreground.at("w").get<float>()};
        auto const& background = filter_json.at("background");
        filter->colors.background = {
            background.at("x").get<float>(),
            background.at("y").get<float>(),
            background.at("z").get<float>(),
            background.at("w").get<float>()};

        auto const& conditions_json = filter_json.at("conditions");
        if (!conditions_json.is_array())
        {
            throw std::invalid_argument("'conditions' must be an array");
        }

        std::vector<Condition::Ptr> conditions{};
        for (auto const& condition_json : conditions_json)
        {
            auto condition = std::make_shared<Condition>();
            condition->id = Graphite::Common::Utility::UniqueID::Generate();
            condition->over_column_id = Graphite::Common::Utility::UniqueID{
                condition_json.at("over_column_id").get<std::string>()};
            condition->over_column_display_name =
                condition_json.at("over_column_display_name").get<std::string>();
            condition->data = condition_json.at("data").get<std::string>();
            (*condition)[EConditionFlag::IsRegex] = condition_json.at("is_regex").get<bool>();
            (*condition)[EConditionFlag::IsEquals] = condition_json.at("is_equals").get<bool>();
            (*condition)[EConditionFlag::IsCaseSensitive] =
                condition_json.at("is_case_sensitive").get<bool>();
            conditions.push_back(std::move(condition));
        }

        filter->conditions.Init(std::vector(conditions), std::move(conditions));
        filters.push_back(std::move(filter));
    }

    tab->filters.Init(std::vector(filters), std::move(filters));
    tab->UpdateImGuiID();
    return tab;
}

} // namespace Beaver::Application::Data::Filters
