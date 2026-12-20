/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Data.cpp
/// @author Alexandru Delegeanu
/// @version 0.3
/// @brief Implementation of @see BeaverData/Data.hpp::Tabs.
///

#include "Beaver/Data/Data.hpp"

#include <algorithm>

namespace Beaver::Application::Data {

namespace Filters {

void Tab::UpdateImGuiID()
{
    imgui_id = name + "###" + id.ToString();
}

} // namespace Filters

namespace Logs {

std::string JoinLogRow(
    std::size_t const row_index,
    std::span<std::string const> const fields,
    bool const include_index)
{
    std::string output{};
    if (include_index)
    {
        output = std::to_string(row_index);
    }

    for (auto const& field : fields)
    {
        if (!output.empty())
        {
            output += ' ';
        }
        output += field;
    }
    return output;
}

void UpsertImportedLog(std::vector<ImportedLog>& logs, ImportedLog log)
{
    if (auto const it = std::ranges::find_if(
            logs, [&log](ImportedLog const& existing) { return existing.path == log.path; });
        it != logs.end())
    {
        *it = std::move(log);
        return;
    }

    logs.push_back(std::move(log));
}

bool RemoveImportedLog(std::vector<ImportedLog>& logs, std::filesystem::path const& path)
{
    auto const removed =
        std::erase_if(logs, [&path](ImportedLog const& log) { return log.path == path; });
    return removed != 0;
}

} // namespace Logs

} // namespace Beaver::Application::Data
