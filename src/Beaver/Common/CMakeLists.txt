# --- 1. Interface ---
add_library(beaver_common_interface INTERFACE)

target_include_directories(beaver_common_interface INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# --- 2. Implementation ---
add_library(beaver_common_impl STATIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Math.cpp
)

set_target_properties(beaver_common_impl PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# target_precompile_headers(beaver_common_impl REUSE_FROM beaver_pch)

target_link_libraries(beaver_common_impl PRIVATE
    project_compile_options
    external_imgui
    external_icons_codicons
    beaver_common_interface
    graphite_logger_interface
)

target_include_directories(beaver_common_impl PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)
