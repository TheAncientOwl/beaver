/// --------------------------------------------------------------------------
///                     Copyright (c) by Beaver 2026
/// --------------------------------------------------------------------------
/// @license https://github.com/TheAncientOwl/beaver/blob/main/LICENSE
///
/// @file UITests.cpp
/// @author Alexandru Delegeanu
/// @version 1.7
/// @brief Beaver UI automation tests.
///

#include "UITests.hpp"

#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>

#include "IconsCodicons.h"
#include "imgui_te_context.h"
#include "imgui_te_engine.h"

namespace Beaver::Application {

struct ViewLifecycleTest
{
    const char* name;
    const char* window;
    const char* menu_item;
};

namespace {

void ResetFiltersToDefault(ImGuiTestContext* context);
void RestoreApplicationAfterUiTest(ImGuiTestContext* context);

void EnsureLogsViewOpen(ImGuiTestContext* context)
{
    constexpr char logs_window[] = "//" ICON_CI_OUTPUT " Logs";
    if (context->WindowInfo(logs_window, ImGuiTestOpFlags_NoError).Window == nullptr)
    {
        context->MenuClick(
            "//##MainMenuBar/" ICON_CI_SQUIRREL " Views/" ICON_CI_EYE_CLOSED " Logs");
        context->Yield(2);
    }

    ImGuiWindow* window = context->WindowInfo(logs_window, ImGuiTestOpFlags_NoError).Window;
    IM_CHECK(window != nullptr);
}

bool SelectLogsSearchColumn(ImGuiTestContext* context, char const* column)
{
    context->ItemClick("//" ICON_CI_OUTPUT " Logs/##search_column");
    context->Yield(1);

    std::string const option_path{"//$FOCUSED/" + std::string{column}};
    if (!context->ItemExists(option_path.c_str()))
    {
        context->PopupCloseAll();
        return false;
    }

    context->ItemClick(option_path.c_str());
    context->Yield(1);
    return true;
}

void RunViewLifecycleTest(ImGuiTestContext* context)
{
    auto const* view = static_cast<ViewLifecycleTest const*>(context->Test->UserData);

    context->WindowFocus(view->window);
    IM_CHECK_EQ(context->UiContext->NavWindow, context->WindowInfo(view->window).Window);

    context->WindowClose(view->window);
    context->Yield(2);
    IM_CHECK(context->WindowInfo(view->window, ImGuiTestOpFlags_NoError).Window == nullptr);

    char menu_path[160]{};
    std::snprintf(
        menu_path, sizeof(menu_path), "##MainMenuBar/" ICON_CI_SQUIRREL " Views/%s", view->menu_item);
    context->MenuClick(menu_path);
    context->Yield(2);

    ImGuiWindow* reopened_window = context->WindowInfo(view->window).Window;
    IM_CHECK(reopened_window != nullptr);
    context->WindowFocus(view->window);
    IM_CHECK_EQ(context->UiContext->NavWindow, reopened_window);
}

void RegisterViewLifecycleTest(ImGuiTestEngine* engine, ViewLifecycleTest const* view)
{
    ImGuiTest* test =
        ImGuiTestEngine_RegisterTest(engine, "beaver/workspace", view->name, __FILE__, __LINE__);
    test->UserData = const_cast<ViewLifecycleTest*>(view);
    test->TestFunc = RunViewLifecycleTest;
    test->TeardownFunc = RestoreApplicationAfterUiTest;
}

void SelectDummyLogsPlugin(ImGuiTestContext* context)
{
    context->WindowFocus("//" ICON_CI_SETTINGS_GEAR " Settings");
    context->Yield(2);
    context->SetRef("//" ICON_CI_SETTINGS_GEAR " Settings");
    context->ItemClick("**/Logs Plugins");
    ImGuiTestItemInfo const import_plugins = context->ItemInfo("**/" ICON_CI_EXTENSIONS);
    context->MouseMoveToPos(ImVec2(
        import_plugins.RectFull.Max.x + ImGui::GetStyle().ItemSpacing.x,
        import_plugins.RectFull.GetCenter().y));
    context->MouseClick();
    context->Yield(2);

    std::string dummy_plugin_item_path;
    for (char const* filename_stem :
         {"libbeaver_logs_plugin__dummy_plugin",
          "beaver_logs_plugin__dummy_plugin",
          "dummy-ui-plugin"})
    {
        for (char const* extension : {".dylib", ".so", ".dll"})
        {
            std::string const item_path = std::string{"**/"} + filename_stem + extension;
            if (context->ItemExists(item_path.c_str()))
            {
                dummy_plugin_item_path = item_path;
                break;
            }
        }
        if (!dummy_plugin_item_path.empty())
            break;
    }
    IM_CHECK(!dummy_plugin_item_path.empty());
    if (dummy_plugin_item_path.empty())
        return;
    context->ItemClick(dummy_plugin_item_path.c_str());
    context->Yield(5);
    context->PopupCloseAll();
    context->Yield(2);
    EnsureLogsViewOpen(context);
    context->WindowFocus("//" ICON_CI_OUTPUT " Logs");
}

bool SelectFilterColumn(ImGuiTestContext* context, const char* column)
{
    ImGuiTestItemInfo const case_sensitive = context->ItemInfo("**/" ICON_CI_CASE_SENSITIVE);
    for (float offset = 5.0f; offset <= 150.0f; offset += 5.0f)
    {
        context->MouseMoveToPos(
            ImVec2(case_sensitive.RectFull.Min.x - offset, case_sensitive.RectFull.GetCenter().y));
        context->MouseClick();
        context->Yield(1);
        std::string const item_path{"//$FOCUSED/" + std::string{column}};
        if (context->ItemExists(item_path.c_str()))
        {
            context->ItemClick(item_path.c_str());
            return true;
        }
        context->PopupCloseAll();
    }
    return false;
}

int CountItems(ImGuiTestContext* context, ImGuiTestRef parent, const char* label)
{
    ImGuiTestItemList items;
    context->GatherItems(&items, parent);
    int count = 0;
    for (const ImGuiTestItemInfo& item : items)
        if (std::strstr(item.DebugLabel, label) != nullptr)
            ++count;
    return count;
}

void CloseWindowIfOpen(ImGuiTestContext* context, const char* path)
{
    if (context->WindowInfo(path, ImGuiTestOpFlags_NoError).Window != nullptr)
    {
        context->WindowClose(path);
        context->Yield(1);
    }
}

bool CanCopyLogPayloadFromVisibleRows(
    ImGuiTestContext* context,
    ImGuiWindow* logs_window,
    std::string_view payload_fragment)
{
    ImGui::SetClipboardText("");
    ImGuiTestItemInfo const toolbar_item = context->ItemInfo(
        "//" ICON_CI_OUTPUT " Logs/**/" ICON_CI_CASE_SENSITIVE);
    float const row_height = ImGui::GetTextLineHeight() + ImGui::GetStyle().CellPadding.y * 2.0f;
    for (int row = 0; row < 12; ++row)
    {
        float const row_y =
            toolbar_item.RectFull.Max.y + row_height * (static_cast<float>(row) + 1.5f);
        for (float column_fraction : {0.2f, 0.5f, 0.8f})
        {
            context->MouseMoveToPos(ImVec2(
                logs_window->InnerRect.Min.x + logs_window->InnerRect.GetWidth() * column_fraction,
                row_y));
            context->MouseClick();
            context->Yield(1);
            context->KeyPress(ImGuiMod_Ctrl | ImGuiKey_C);
            char const* copied_row = ImGui::GetClipboardText();
            if (copied_row != nullptr && std::string_view{copied_row}.contains(payload_fragment))
            {
                return true;
            }
        }
    }
    return false;
}

void ResetFiltersToDefault(ImGuiTestContext* context)
{
    int tab_removals = 0;
    if (std::strcmp(context->Test->Name, "exercises_filter_controls") == 0)
        tab_removals = 2;
    else if (std::strcmp(context->Test->Name, "exercises_filter_structure_and_files") == 0)
        tab_removals = 1;
    else
        return;

    context->PopupCloseAll();
    CloseWindowIfOpen(context, "//Import Filter Tab");
    CloseWindowIfOpen(context, "//Export Filter Tab");

    constexpr char filters_window[] = "//" ICON_CI_WAND " Filters";
    if (context->WindowInfo(filters_window, ImGuiTestOpFlags_NoError).Window == nullptr)
    {
        context->MenuClick(
            "##MainMenuBar/" ICON_CI_SQUIRREL " Views/" ICON_CI_EYE_CLOSED " Filters");
        context->Yield(2);
    }
    context->WindowFocus(filters_window);
    context->SetRef(filters_window);

    ImGuiTestItemInfo const disable_filters = context->ItemInfo("**/" ICON_CI_MUTE);
    if (!(disable_filters.ItemFlags & ImGuiItemFlags_Disabled))
    {
        context->ItemClick(disable_filters.ID);
        for (int frame = 0; frame < 120; ++frame)
        {
            context->Yield(1);
            if (!(context->ItemInfo("**/" ICON_CI_MUTE).ItemFlags & ImGuiItemFlags_Disabled))
                break;
        }
    }

    for (int attempt = 0; attempt < tab_removals; ++attempt)
    {
        ImGuiTestItemInfo const delete_tab = context->ItemInfo("**/" ICON_CI_TRASH);
        ImGuiTestItemInfo const tab_name_item = context->ItemInfo("**/##tab_name");
        IM_CHECK(delete_tab.ID != 0);
        IM_CHECK(delete_tab.RectFull.Max.y < tab_name_item.RectFull.Min.y);
        if (delete_tab.ID == 0 || delete_tab.RectFull.Max.y >= tab_name_item.RectFull.Min.y)
            return;

        context->MouseMoveToPos(delete_tab.RectFull.GetCenter());
        context->MouseClick();
        context->Yield(3);
    }

    IM_CHECK_STR_EQ(context->ItemReadAsString("**/##tab_name"), "Tab1");
    IM_CHECK_STR_EQ(context->ItemReadAsString("**/##filter_name"), "Filter1");
    if (!context->ItemIsChecked("**/Active"))
        context->ItemClick("**/Active");
    context->Yield(2);

    ImGuiTestItemInfo const save_filters = context->ItemInfo("**/" ICON_CI_SAVE);
    if (save_filters.ID != 0 && !(save_filters.ItemFlags & ImGuiItemFlags_Disabled))
    {
        context->ItemClick(save_filters.ID);
        context->Yield(2);
    }
}

void RestoreApplicationAfterUiTest(ImGuiTestContext* context)
{
    context->PopupCloseAll();
    CloseWindowIfOpen(context, "//Import Log Plugins");
    CloseWindowIfOpen(context, "//Export Logs");
    CloseWindowIfOpen(context, "//" ICON_CI_ROCKET " Select Logs File to Import");
    ResetFiltersToDefault(context);

    context->WindowFocus("//" ICON_CI_OUTPUT " Logs");
    context->SetRef("//" ICON_CI_OUTPUT " Logs");
    if (context->ItemExists("**/" ICON_CI_CLOSE))
    {
        context->ItemClick("**/" ICON_CI_CLOSE);
        context->Yield(2);
    }

    context->WindowFocus("//" ICON_CI_SETTINGS_GEAR " Settings");
    context->Yield(2);
    context->SetRef("//" ICON_CI_SETTINGS_GEAR " Settings");
    context->ItemClick("**/" ICON_CI_SETTINGS " Options");
    if (!context->ItemIsChecked("**/Show logs table index"))
        context->ItemClick("**/Show logs table index");

    IM_CHECK(context->ItemExists("**/Logs Plugins"));
    context->ItemClick("**/Logs Plugins");
    context->Yield(2);
    IM_CHECK(context->ItemExists("**/" ICON_CI_EXTENSIONS));
    ImGuiTestItemInfo const import_plugins = context->ItemInfo("**/" ICON_CI_EXTENSIONS);
    context->MouseMoveToPos(ImVec2(
        import_plugins.RectFull.Max.x + ImGui::GetStyle().ItemSpacing.x,
        import_plugins.RectFull.GetCenter().y));
    context->MouseClick();
    context->Yield(2);
    IM_CHECK(context->ItemExists("//$FOCUSED/No plugin"));
    context->ItemClick("//$FOCUSED/No plugin");
    context->Yield(3);
    context->PopupCloseAll();

    context->WindowFocus("//" ICON_CI_SYMBOL_EVENT " Dev");
    context->SetRef("//" ICON_CI_SYMBOL_EVENT " Dev");
    context->ItemInputValue("**/##Search", ".");
    context->ItemClick("**/" ICON_CI_UNMUTE " Enable All");
    static constexpr const char* levels[] = {
        ICON_CI_SEARCH " Scope",
        ICON_CI_DEBUG " Debug",
        ICON_CI_SURROUND_WITH " Trace",
        ICON_CI_INFO " Info",
        ICON_CI_WARNING " Warn",
        ICON_CI_ERROR " Error",
        ICON_CI_CIRCLE_SLASH " Critical",
    };
    for (const char* level : levels)
    {
        char ref[128]{};
        std::snprintf(ref, sizeof(ref), "**/%s", level);
        context->ScrollToItemX(ref);
        if (!context->ItemIsChecked(ref))
            context->ItemClick(ref);
    }
}

} // namespace

void RegisterImGuiTests(void* engine_opaque)
{
    auto* engine = static_cast<ImGuiTestEngine*>(engine_opaque);

    ImGuiTest* test = IM_REGISTER_TEST(engine, "beaver/plugins", "selects_dummy_logs_plugin");
    test->TeardownFunc = RestoreApplicationAfterUiTest;
    test->TestFunc = SelectDummyLogsPlugin;

    test = IM_REGISTER_TEST(engine, "beaver/workspace", "renders_primary_views");
    test->TeardownFunc = RestoreApplicationAfterUiTest;
    test->TestFunc = [](ImGuiTestContext* context) {
        IM_CHECK(context->WindowInfo(ICON_CI_WAND " Filters").Window != nullptr);
        IM_CHECK(context->WindowInfo(ICON_CI_ARCHIVE " Storage").Window != nullptr);
        IM_CHECK(context->WindowInfo(ICON_CI_SETTINGS_GEAR " Settings").Window != nullptr);
        IM_CHECK(context->WindowInfo(ICON_CI_TELESCOPE " About").Window != nullptr);
        IM_CHECK(context->WindowInfo(ICON_CI_OUTPUT " Logs").Window != nullptr);
        IM_CHECK(context->WindowInfo(ICON_CI_OUTPUT " All Logs").Window != nullptr);
        IM_CHECK(context->WindowInfo(ICON_CI_SYMBOL_EVENT " Dev").Window != nullptr);
        SelectDummyLogsPlugin(context);
    };

    test = IM_REGISTER_TEST(engine, "beaver/settings", "toggles_logs_table_index");
    test->TeardownFunc = RestoreApplicationAfterUiTest;
    test->TestFunc = [](ImGuiTestContext* context) {
        context->WindowFocus(ICON_CI_SETTINGS_GEAR " Settings");
        context->SetRef(ICON_CI_SETTINGS_GEAR " Settings");
        context->ItemClick("**/" ICON_CI_SETTINGS " Options");

        bool const initially_checked = context->ItemIsChecked("**/Show logs table index");
        context->ItemClick("**/Show logs table index");
        IM_CHECK_EQ(context->ItemIsChecked("**/Show logs table index"), !initially_checked);

        context->ItemClick("**/Show logs table index");
        IM_CHECK_EQ(context->ItemIsChecked("**/Show logs table index"), initially_checked);
    };

    test = IM_REGISTER_TEST(engine, "beaver/logs", "exercises_search_controls");
    test->TeardownFunc = RestoreApplicationAfterUiTest;
    test->TestFunc = [](ImGuiTestContext* context) {
        SelectDummyLogsPlugin(context);
        context->WindowFocus("//" ICON_CI_OUTPUT " Logs");
        context->SetRef("//" ICON_CI_OUTPUT " Logs");

        IM_CHECK(SelectLogsSearchColumn(context, "Level"));
        context->Yield(2);

        context->Yield(20);
        ImGuiWindow* logs_window = context->WindowInfo("//" ICON_CI_OUTPUT " Logs").Window;
        IM_CHECK(logs_window != nullptr);
        if (logs_window == nullptr)
            return;

        ImGuiTestItemInfo search_case = context->ItemInfo("**/" ICON_CI_CASE_SENSITIVE);
        ImGui::SetClipboardText("");
        bool copied_dummy_row = false;
        float const row_height = ImGui::GetTextLineHeight() + ImGui::GetStyle().CellPadding.y * 2.0f;
        for (int row = 0; row < 12 && !copied_dummy_row; ++row)
        {
            float const row_y =
                search_case.RectFull.Max.y + row_height * (static_cast<float>(row) + 1.5f);
            for (float column_fraction : {0.2f, 0.5f, 0.8f})
            {
                context->MouseMoveToPos(ImVec2(
                    logs_window->InnerRect.Min.x + logs_window->InnerRect.GetWidth() * column_fraction,
                    row_y));
                context->MouseClick();
                context->Yield(1);
                context->KeyPress(ImGuiMod_Ctrl | ImGuiKey_C);
                char const* copied_row = ImGui::GetClipboardText();
                if (copied_row != nullptr &&
                    std::string_view{copied_row}.contains("Dummy log entry number"))
                {
                    copied_dummy_row = true;
                    break;
                }
            }
        }
        IM_CHECK(copied_dummy_row);

        context->ItemClick("**/" ICON_CI_CASE_SENSITIVE);
        context->ItemClick("**/" ICON_CI_CASE_SENSITIVE);
        context->ItemClick("**/" ICON_CI_REGEX);
        context->ItemClick("**/" ICON_CI_REGEX);

        bool const initially_inverted = context->ItemExists("**/!=");
        context->ItemClick(initially_inverted ? "**/!=" : "**/=");
        IM_CHECK(context->ItemExists(initially_inverted ? "**/=" : "**/!="));
        context->ItemClick(initially_inverted ? "**/=" : "**/!=");
        IM_CHECK(context->ItemExists(initially_inverted ? "**/!=" : "**/="));

        context->ItemInputValue("**/##log_search_pattern", "error");
        IM_CHECK_STR_EQ(context->ItemReadAsString("**/##log_search_pattern"), "error");
        ImGuiTestItemInfo const previous_match = context->ItemInfo("**/" ICON_CI_CHEVRON_LEFT);
        context->MouseMoveToPos(previous_match.RectFull.GetCenter());
        context->MouseClick();
        IM_CHECK_STR_EQ(context->ItemReadAsString("**/##log_search_pattern"), "error");
        context->ItemClick("**/" ICON_CI_SEARCH);
        context->Yield(4);
        IM_CHECK(!(context->ItemInfo("**/" ICON_CI_CHEVRON_RIGHT).ItemFlags & ImGuiItemFlags_Disabled));
        context->ItemClick("**/" ICON_CI_CHEVRON_RIGHT);
        context->Yield(2);
        context->ItemClick("**/" ICON_CI_CHEVRON_LEFT);
        context->Yield(2);
        context->ItemClick("**/" ICON_CI_CLOSE);
        IM_CHECK_STR_EQ(context->ItemReadAsString("**/##log_search_pattern"), "");

        IM_CHECK(SelectLogsSearchColumn(context, "Payload"));
        search_case = context->ItemInfo("**/" ICON_CI_CASE_SENSITIVE);
        context->ItemInputValue("**/##log_search_pattern", "Dummy log entry number 1[23]");
        context->ItemClick("**/" ICON_CI_SEARCH);
        context->Yield(5);
        IM_CHECK(CanCopyLogPayloadFromVisibleRows(
            context, logs_window, "Dummy log entry number 12"));
        IM_CHECK(CanCopyLogPayloadFromVisibleRows(
            context, logs_window, "Dummy log entry number 13"));

        context->ItemClick("**/" ICON_CI_CHEVRON_RIGHT);
        context->Yield(5);
        IM_CHECK(CanCopyLogPayloadFromVisibleRows(
            context, logs_window, "Dummy log entry number 13"));
        IM_CHECK(CanCopyLogPayloadFromVisibleRows(
            context, logs_window, "Dummy log entry number 12"));

        context->ItemClick("**/" ICON_CI_CHEVRON_LEFT);
        context->Yield(5);
        IM_CHECK(CanCopyLogPayloadFromVisibleRows(
            context, logs_window, "Dummy log entry number 12"));
        IM_CHECK(CanCopyLogPayloadFromVisibleRows(
            context, logs_window, "Dummy log entry number 13"));

        context->ItemClick("**/" ICON_CI_CLOSE);

        context->ItemInputValue("**/##log_search_pattern", "Channel1");
        context->ItemClick("**/##log_search_pattern");
        context->KeyPress(ImGuiKey_Enter);
        context->Yield(4);
        IM_CHECK_STR_EQ(context->ItemReadAsString("**/##log_search_pattern"), "Channel1");
        context->ItemClick("**/" ICON_CI_CLOSE);
    };

    test = IM_REGISTER_TEST(engine, "beaver/file", "opens_export_dialog_for_loaded_logs");
    test->TeardownFunc = RestoreApplicationAfterUiTest;
    test->TestFunc = [](ImGuiTestContext* context) {
        SelectDummyLogsPlugin(context);
        context->MenuClick(
            "//##MainMenuBar/" ICON_CI_CODE_OSS " File/" ICON_CI_EXPORT " Export Logs...");
        context->Yield(2);

        IM_CHECK(context->WindowInfo("//" ICON_CI_EXPORT " Export Logs").Window != nullptr);
        context->WindowClose("//" ICON_CI_EXPORT " Export Logs");
        context->Yield(2);
        IM_CHECK(
            context->WindowInfo("//" ICON_CI_EXPORT " Export Logs", ImGuiTestOpFlags_NoError).Window ==
            nullptr);
        context->PopupCloseAll();
    };

    test = IM_REGISTER_TEST(engine, "beaver/filters", "exercises_filter_controls");
    test->TeardownFunc = RestoreApplicationAfterUiTest;
    test->TestFunc = [](ImGuiTestContext* context) {
        SelectDummyLogsPlugin(context);
        ResetFiltersToDefault(context);
        context->WindowFocus("//" ICON_CI_WAND " Filters");
        context->SetRef("//" ICON_CI_WAND " Filters");

        context->ItemInputValue("**/##tab_name", "Errors");
        IM_CHECK_STR_EQ(context->ItemReadAsString("**/##tab_name"), "Errors");
        context->ItemInputValue("**/##filter_name", "Errors");
        IM_CHECK_STR_EQ(context->ItemReadAsString("**/##filter_name"), "Errors");

        ImGuiTestItemInfo const priority = context->ItemInfo("**/##prio");
        auto open_color_picker = [&](float& offset) {
            for (; offset <= 100.0f; offset += 5.0f)
            {
                context->MouseMoveToPos(
                    ImVec2(priority.RectFull.Min.x - offset, priority.RectFull.GetCenter().y));
                context->MouseClick();
                context->Yield(1);
                if (context->ItemExists("//$FOCUSED/##opacity"))
                {
                    return true;
                }
            }
            return false;
        };

        float color_offset = 5.0f;
        IM_CHECK(open_color_picker(color_offset));
        ImGuiWindow* color_popup = context->WindowInfo("//$FOCUSED").Window;
        IM_CHECK(color_popup != nullptr);
        context->MouseMoveToPos(ImVec2(
            color_popup->InnerRect.Min.x + color_popup->InnerRect.GetWidth() * 0.70f,
            color_popup->InnerRect.Min.y + 90.0f));
        context->MouseClick();
        context->ItemInputValue("//$FOCUSED/##opacity", 0.75f);
        context->PopupCloseAll();

        color_offset += 5.0f;
        IM_CHECK(open_color_picker(color_offset));
        color_popup = context->WindowInfo("//$FOCUSED").Window;
        IM_CHECK(color_popup != nullptr);
        context->MouseMoveToPos(ImVec2(
            color_popup->InnerRect.Min.x + color_popup->InnerRect.GetWidth() * 0.30f,
            color_popup->InnerRect.Min.y + 90.0f));
        context->MouseClick();
        context->ItemInputValue("//$FOCUSED/##opacity", 0.60f);
        context->PopupCloseAll();

        IM_CHECK(SelectFilterColumn(context, "Level"));
        context->ItemInputValue("**/##condition_data", "error");
        IM_CHECK_STR_EQ(context->ItemReadAsString("**/##condition_data"), "error");

        context->ItemInputValue("**/##prio", 7);
        IM_CHECK_EQ(context->ItemReadAsInt("**/##prio"), 7);
        context->ItemInputValue("**/##prio", 0);

        bool const highlight_only = context->ItemIsChecked("**/Highlight Only");
        context->ItemClick("**/Highlight Only");
        IM_CHECK_EQ(context->ItemIsChecked("**/Highlight Only"), !highlight_only);
        context->ItemClick("**/Highlight Only");

        context->ItemClick("**/" ICON_CI_CASE_SENSITIVE);
        context->ItemClick("**/" ICON_CI_CASE_SENSITIVE);
        context->ItemClick("**/" ICON_CI_REGEX);
        context->ItemClick("**/" ICON_CI_REGEX);
        context->ItemClick("**/" ICON_CI_THREE_BARS);
        context->ItemClick("**/" ICON_CI_THREE_BARS);

        ImGuiTestItemInfo const add_tab = context->ItemInfo("**/" ICON_CI_NEW_FOLDER);
        context->MouseMoveToPos(add_tab.RectFull.GetCenter());
        context->MouseClick();
        context->Yield(10);
        context->MouseMoveToPos(ImVec2(add_tab.RectFull.Max.x + 90.0f, add_tab.RectFull.GetCenter().y));
        context->MouseClick();
        context->Yield(2);
        context->ItemInputValue("**/##tab_name", "Channel 1");
        IM_CHECK_STR_EQ(context->ItemReadAsString("**/##tab_name"), "Channel 1");
        context->ItemInputValue("**/##filter_name", "Channel 1");
        IM_CHECK(SelectFilterColumn(context, "Channel"));
        context->ItemInputValue("**/##condition_data", "Channel1");
        IM_CHECK_STR_EQ(context->ItemReadAsString("**/##condition_data"), "Channel1");
        context->ItemClick("**/" ICON_CI_WAND);
        context->Yield(10);
        IM_CHECK(context->ItemInfo("**/" ICON_CI_WAND).ItemFlags & ImGuiItemFlags_Disabled);

        context->ItemClick("**/" ICON_CI_CHEVRON_RIGHT);
        context->Yield(2);
        context->ItemClick("**/" ICON_CI_CHEVRON_LEFT);
        context->Yield(2);

        context->ItemClick("**/" ICON_CI_MUTE);
        context->Yield(5);
        IM_CHECK(!(context->ItemInfo("**/" ICON_CI_WAND).ItemFlags & ImGuiItemFlags_Disabled));
    };

    test = IM_REGISTER_TEST(engine, "beaver/filters", "exercises_filter_structure_and_files");
    test->TeardownFunc = RestoreApplicationAfterUiTest;
    test->TestFunc = [](ImGuiTestContext* context) {
        SelectDummyLogsPlugin(context);
        ResetFiltersToDefault(context);
        context->WindowFocus("//" ICON_CI_WAND " Filters");
        context->SetRef("//" ICON_CI_WAND " Filters");

        int const filters_before =
            CountItems(context, "//" ICON_CI_WAND " Filters", "##filter_name");
        auto find_add_filter = [&]() {
            ImGuiTestItemInfo const tab_name = context->ItemInfo("**/##tab_name");
            ImGuiTestItemList tab_items;
            context->GatherItems(&tab_items, "//" ICON_CI_WAND " Filters");
            for (const ImGuiTestItemInfo& item : tab_items)
            {
                if (std::strcmp(item.DebugLabel, ICON_CI_PLUS) == 0 &&
                    item.ParentID == tab_name.ParentID &&
                    item.RectFull.Min.y < tab_name.RectFull.Max.y &&
                    item.RectFull.Max.y > tab_name.RectFull.Min.y &&
                    item.RectFull.Max.x < tab_name.RectFull.Min.x)
                    return item;
            }
            return ImGuiTestItemInfo{};
        };

        int filters_after = filters_before;
        for (int attempt = 0; attempt < 3 && filters_after == filters_before; ++attempt)
        {
            ImGuiTestItemInfo const add_filter = find_add_filter();
            IM_CHECK(add_filter.ID != 0);
            if (add_filter.ID == 0 || add_filter.Window == nullptr)
            {
                break;
            }

            context->WindowFocus(add_filter.Window->ID);
            ImGuiTestItemInfo const refreshed_add_filter = context->ItemInfo(add_filter.ID);
            context->MouseMoveToPos(refreshed_add_filter.RectFull.GetCenter());
            context->MouseClick();
            for (int frame = 0; frame < 12 && filters_after == filters_before; ++frame)
            {
                context->Yield(1);
                filters_after = CountItems(context, "//" ICON_CI_WAND " Filters", "##filter_name");
            }
        }
        IM_CHECK_EQ(filters_after, filters_before + 1);

        int const conditions_before =
            CountItems(context, "//" ICON_CI_WAND " Filters", "##condition_data");
        ImGuiTestItemInfo const target_filter = context->ItemInfo("**/##filter_name");
        ImGuiTestItemList filter_items;
        context->GatherItems(&filter_items, "//" ICON_CI_WAND " Filters");
        const ImGuiTestItemInfo* add_condition = nullptr;
        for (const ImGuiTestItemInfo& item : filter_items)
        {
            if (std::strcmp(item.DebugLabel, ICON_CI_PLUS) == 0 &&
                item.ParentID == target_filter.ParentID)
            {
                add_condition = &item;
                break;
            }
        }
        IM_CHECK(add_condition != nullptr);
        context->MouseMoveToPos(add_condition->RectFull.GetCenter());
        context->MouseClick();
        context->Yield(8);
        IM_CHECK_EQ(
            CountItems(context, "//" ICON_CI_WAND " Filters", "##condition_data"),
            conditions_before + 1);

        context->ItemClick("**/" ICON_CI_SAVE);
        context->Yield(3);

        context->ItemClick("**/" ICON_CI_REPO_PULL);
        IM_CHECK(context->WindowInfo("//Import Filter Tab").Window != nullptr);
        context->WindowClose("//Import Filter Tab");
        context->Yield(2);

        context->ItemClick("**/" ICON_CI_REPO_PUSH);
        IM_CHECK(context->WindowInfo("//Export Filter Tab").Window != nullptr);
        context->WindowClose("//Export Filter Tab");
        context->Yield(2);
    };

    static constexpr ViewLifecycleTest lifecycle_tests[] = {
        {"closes_reopens_and_focuses_logs", ICON_CI_OUTPUT " Logs", ICON_CI_EYE_CLOSED " Logs"},
        {"closes_reopens_and_focuses_all_logs", ICON_CI_OUTPUT " All Logs", ICON_CI_EYE_CLOSED " All Logs"},
        {"closes_reopens_and_focuses_filters", ICON_CI_WAND " Filters", ICON_CI_EYE_CLOSED " Filters"},
        {"closes_reopens_and_focuses_storage", ICON_CI_ARCHIVE " Storage", ICON_CI_EYE_CLOSED " Storage"},
        {"closes_reopens_and_focuses_settings",
         ICON_CI_SETTINGS_GEAR " Settings",
         ICON_CI_EYE_CLOSED " Settings"},
        {"closes_reopens_and_focuses_about", ICON_CI_TELESCOPE " About", ICON_CI_EYE_CLOSED " About"},
        {"closes_reopens_and_focuses_debug", ICON_CI_SYMBOL_EVENT " Dev", ICON_CI_EYE_CLOSED " Debug"},
    };
    for (ViewLifecycleTest const& view : lifecycle_tests)
        RegisterViewLifecycleTest(engine, &view);

    test = IM_REGISTER_TEST(engine, "beaver/settings", "edits_custom_theme_controls");
    test->TeardownFunc = RestoreApplicationAfterUiTest;
    test->TestFunc = [](ImGuiTestContext* context) {
        context->WindowFocus(ICON_CI_SETTINGS_GEAR " Settings");
        context->SetRef(ICON_CI_SETTINGS_GEAR " Settings");
        context->ItemClick("**/" ICON_CI_SYMBOL_COLOR " Theme");

        context->ItemClick("**/Copy");
        context->Yield(2);
        IM_CHECK(context->ItemExists("**/##theme_name"));
        context->ItemInputValue("**/##theme_name", "Automation Theme");
        context->ItemClick("**/Save");

        bool const anti_alias_lines = context->ItemIsChecked("**/Anti-aliased lines");
        context->ItemClick("**/Anti-aliased lines");
        IM_CHECK_EQ(context->ItemIsChecked("**/Anti-aliased lines"), !anti_alias_lines);
        context->ItemClick("**/Anti-aliased lines");

        bool const anti_alias_fill = context->ItemIsChecked("**/Anti-aliased fill");
        context->ItemClick("**/Anti-aliased fill");
        IM_CHECK_EQ(context->ItemIsChecked("**/Anti-aliased fill"), !anti_alias_fill);
        context->ItemClick("**/Anti-aliased fill");

        bool const anti_alias_lines_texture =
            context->ItemIsChecked("**/Anti-aliased lines use texture");
        context->ItemClick("**/Anti-aliased lines use texture");
        IM_CHECK_EQ(
            context->ItemIsChecked("**/Anti-aliased lines use texture"), !anti_alias_lines_texture);
        context->ItemClick("**/Anti-aliased lines use texture");

        std::string const rounding = context->ItemReadAsString("**/WindowRounding/##value");
        context->ItemClick("**/WindowRounding/+##plus");
        context->ItemClick("**/WindowRounding/-##minus");
        IM_CHECK_STR_EQ(context->ItemReadAsString("**/WindowRounding/##value"), rounding.c_str());

        context->ItemClick("**/Delete");
    };

    test = IM_REGISTER_TEST(engine, "beaver/settings", "exercises_theme_sizes");
    test->TeardownFunc = RestoreApplicationAfterUiTest;
    test->TestFunc = [](ImGuiTestContext* context) {
        context->WindowFocus("//" ICON_CI_SETTINGS_GEAR " Settings");
        context->SetRef("//" ICON_CI_SETTINGS_GEAR " Settings");
        context->ItemClick("**/" ICON_CI_SYMBOL_COLOR " Theme");
        context->Yield(2);

        float const original_rounding = context->ItemReadAsFloat("**/WindowRounding/##value");
        context->ItemInputValue("**/WindowRounding/##value", 5.5f);
        IM_CHECK_FLOAT_EQ(context->ItemReadAsFloat("**/WindowRounding/##value"), 5.5f);
        context->ItemInputValue("**/WindowRounding/##value", original_rounding);
    };

    test = IM_REGISTER_TEST(engine, "beaver/dev", "exercises_logger_controls");
    test->TeardownFunc = RestoreApplicationAfterUiTest;
    test->TestFunc = [](ImGuiTestContext* context) {
        context->WindowFocus(ICON_CI_SYMBOL_EVENT " Dev");
        context->SetRef(ICON_CI_SYMBOL_EVENT " Dev");
        context->ItemClick("**/##Search");
        context->ItemInputValue("**/##Search", "FiltersView");
        context->ItemClick("**/" ICON_CI_UNMUTE " Enable All");
        context->ItemClick("**/" ICON_CI_MUTE " Disable All");
        context->ItemClick("**/" ICON_CI_UNMUTE " Enable All");

        context->ItemInputValue("**/##Search", ".");
        static constexpr const char* levels[] = {
            ICON_CI_SEARCH " Scope",
            ICON_CI_DEBUG " Debug",
            ICON_CI_SURROUND_WITH " Trace",
            ICON_CI_INFO " Info",
            ICON_CI_WARNING " Warn",
            ICON_CI_ERROR " Error",
            ICON_CI_CIRCLE_SLASH " Critical",
        };
        for (const char* level : levels)
        {
            char ref[128]{};
            std::snprintf(ref, sizeof(ref), "**/%s", level);
            context->ScrollToItemX(ref);
            bool const initially_checked = context->ItemIsChecked(ref);
            context->ItemClick(ref);
            IM_CHECK_EQ(context->ItemIsChecked(ref), !initially_checked);
            context->ItemClick(ref);
        }

        ImGuiTestItemList scopes;
        context->GatherItems(&scopes, "**/ScopesList");
        for (const ImGuiTestItemInfo& item : scopes)
        {
            if (std::strcmp(item.DebugLabel, "##scope_enabled") == 0)
            {
                context->MouseMoveToPos(item.RectFull.GetCenter());
                context->MouseClick();
                context->MouseClick();
                break;
            }
        }
    };

    test = IM_REGISTER_TEST(engine, "beaver/settings", "opens_plugin_import_dialog");
    test->TeardownFunc = RestoreApplicationAfterUiTest;
    test->TestFunc = [](ImGuiTestContext* context) {
        context->WindowFocus(ICON_CI_SETTINGS_GEAR " Settings");
        context->SetRef(ICON_CI_SETTINGS_GEAR " Settings");
        context->ItemClick("**/Logs Plugins");
        context->Yield(2);
        context->ItemClick("**/" ICON_CI_EXTENSIONS);
        context->Yield(2);
        IM_CHECK(context->WindowInfo("//Import Log Plugins").Window != nullptr);
        context->WindowClose("//Import Log Plugins");
        context->Yield(2);
        IM_CHECK(
            context->WindowInfo("//Import Log Plugins", ImGuiTestOpFlags_NoError).Window == nullptr);
    };

    test = IM_REGISTER_TEST(engine, "beaver/import", "opens_and_closes_import_dialog");
    test->TeardownFunc = RestoreApplicationAfterUiTest;
    test->TestFunc = [](ImGuiTestContext* context) {
        constexpr char dialog_title[] = ICON_CI_ROCKET " Select Logs File to Import";
        context->MenuClick("##MainMenuBar/" ICON_CI_CODE_OSS " File/" ICON_CI_ROCKET " Import Logs");
        IM_CHECK(context->WindowInfo(dialog_title).Window != nullptr);

        context->WindowClose(dialog_title);
        context->Yield(2);
        IM_CHECK(context->WindowInfo(dialog_title, ImGuiTestOpFlags_NoError).Window == nullptr);
    };
}

} // namespace Beaver::Application
