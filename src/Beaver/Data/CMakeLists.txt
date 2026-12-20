# --- 1. Interface ---
add_library(beaver_application_data_interface INTERFACE)

target_include_directories(beaver_application_data_interface INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# --- 5. Beaver version compile definition ---
# --- Version Detection ---
if(NOT DEFINED BEAVER_VERSION)
    find_package(Git QUIET)
    if(GIT_FOUND AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
        execute_process(
            COMMAND ${GIT_EXECUTABLE} describe --tags --always --dirty
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            OUTPUT_VARIABLE BEAVER_VERSION
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
    endif()
endif()

# Fallback if git is unavailable or not a repository
if(NOT BEAVER_VERSION)
    set(BEAVER_VERSION "confused-owl")
endif()

# Expose version as a preprocessor definition to the executable
target_compile_definitions(beaver_application_data_interface INTERFACE
    BEAVER_VERSION="${BEAVER_VERSION}"
)

set_target_properties(beaver_application_data_interface PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)


# target_precompile_headers(graphite_application_interface REUSE_FROM beaver_pch)

target_link_libraries(beaver_application_data_interface INTERFACE
    project_compile_options
    graphite_common_interface
    graphite_logger_interface
    graphite_renderer_interface
)

# --- 2. Implementation ---
add_library(beaver_application_data_impl STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/AppState.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Data.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/FiltersSerialization.cpp
)

set_target_properties(beaver_application_data_impl PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# target_precompile_headers(beaver_application_data_impl REUSE_FROM beaver_pch)

target_link_libraries(beaver_application_data_impl PRIVATE
    external_imgui
    project_compile_options
    external_icons_codicons
    graphite_logger_interface
    graphite_common_interface
    beaver_api_interface
    beaver_application_data_interface
)

target_include_directories(beaver_application_data_impl
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/external
)
