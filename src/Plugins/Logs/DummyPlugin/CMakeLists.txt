# --- 1. Interface ---
add_library(beaver_logs_plugin__dummy_plugin_interface INTERFACE)

target_include_directories(beaver_logs_plugin__dummy_plugin_interface INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# --- 2. Implementation ---
add_library(beaver_logs_plugin__dummy_plugin SHARED
    ${CMAKE_CURRENT_SOURCE_DIR}/src/DummyLogsPlugin.cpp
)

set_target_properties(beaver_logs_plugin__dummy_plugin PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/plugins/logs"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/plugins/logs"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/plugins/logs"
)

target_link_libraries(beaver_logs_plugin__dummy_plugin PUBLIC
    project_compile_options
    external_icons_codicons
    external_miocsv
    graphite_interface
    graphite_impl
    graphite_logger_impl
    beaver_api_interface
    beaver_api_impl
    beaver_logs_plugin__dummy_plugin_interface
)

target_compile_definitions(beaver_logs_plugin__dummy_plugin PRIVATE
    GRAPHITE_EXPORTS
)

target_include_directories(beaver_logs_plugin__dummy_plugin PRIVATE
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/src/Graphite/Logger/include
    ${PROJECT_SOURCE_DIR}/external/imgui
)

# --- 3. Install to ~/.beaver/plugins/logs ---
add_custom_command(TARGET beaver_logs_plugin__dummy_plugin POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${BEAVER_PLUGIN_INSTALL_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:beaver_logs_plugin__dummy_plugin> "${BEAVER_PLUGIN_INSTALL_DIR}"
    COMMENT "Copying logs plugin to ${BEAVER_PLUGIN_INSTALL_DIR}"
)

# Also install on every cmake configure to ensure plugin is available even if not rebuilt
add_custom_target(install_dummy_plugin_plugin ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${BEAVER_PLUGIN_INSTALL_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:beaver_logs_plugin__dummy_plugin> "${BEAVER_PLUGIN_INSTALL_DIR}"
    DEPENDS beaver_logs_plugin__dummy_plugin
    COMMENT "Installing logs plugin to ${BEAVER_PLUGIN_INSTALL_DIR}"
)
