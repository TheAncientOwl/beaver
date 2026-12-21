/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file Data.cpp
/// @author Alexandru Delegeanu
/// @version 0.4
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

void WriteTextExportRow(
    std::ostream& output,
    std::span<Beaver::API::LogsPlugin::Private::ABI::Safe::StringView const> const values,
    std::optional<std::size_t> const raw_log_column)
{
    if (raw_log_column && *raw_log_column < values.size())
    {
        auto const& value = values[*raw_log_column];
        output.write(value.data, static_cast<std::streamsize>(value.size));
    }
    else
    {
        for (std::size_t index = 0; index < values.size(); ++index)
        {
            if (index != 0)
            {
                output.put('\t');
            }
            output.write(values[index].data, static_cast<std::streamsize>(values[index].size));
        }
    }
    output.put('\n');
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
