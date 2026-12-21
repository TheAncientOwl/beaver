add_subdirectory(API)
add_subdirectory(Data)
add_subdirectory(SentinelPlugins)
add_subdirectory(Common)

# --- 1. Implementation ---
add_library(beaver_app STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Beaver.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/Views/About/AboutView.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/Views/Dev/DevView.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/Dev/Modules/Logger.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/Views/BaseView.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/MainMenuView.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/Views/Settings/SettingsView.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/Settings/Modules/Theme.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/Settings/Modules/LogsPlugin.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/Settings/Modules/Options.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/Views/LogsTable/LogsTableView.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/LogsTable/LogsTableViewActions.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/LogsTable/AllLogsView.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/Views/Filters/FiltersView.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/Filters/FiltersViewActions.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/Views/Storage/StorageView.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/Views/LogsProgress/LogsProgressView.cpp
)

target_compile_definitions(beaver_app PRIVATE GRAPHITE_LOGGER_BUILD)

set_target_properties(beaver_app PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# target_precompile_headers(beaver_app REUSE_FROM beaver_pch)

target_link_libraries(beaver_app PUBLIC
    external_imgui
    external_icons_codicons
    project_compile_options
    graphite_interface
    graphite_impl
    beaver_api_interface
    beaver_api_impl
    beaver_common_interface
    beaver_common_impl
    beaver_application_data_interface
    beaver_application_data_impl
    beaver_sentinel_plugins_interface
    beaver_sentinel_plugins
)

target_include_directories(beaver_app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_subdirectory(test)
