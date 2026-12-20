# --- 1. Interface ---
add_library(beaver_api_interface INTERFACE)

target_include_directories(beaver_api_interface INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# GoogleTest is needed for standalone clangd of headers in the testing API.
include(FetchContent)
FetchContent_Declare(
  googletest
  SYSTEM
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.18.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# -- 2. Implementation ---
add_library(beaver_api_impl STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Adapter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Interface.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/LogsPluginAdapter.cpp
)

set_target_properties(beaver_api_impl PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# target_precompile_headers(beaver_api_impl REUSE_FROM beaver_pch)

target_link_libraries(beaver_api_impl PRIVATE
    external_imgui
    project_compile_options
    graphite_logger_interface
    graphite_logger_impl
    graphite_settings_impl
    graphite_common_interface
    beaver_api_interface
)

target_include_directories(beaver_api_impl PRIVATE
    ${googletest_SOURCE_DIR}/googletest/include
)

# --- 1. Testing Interface ---
add_library(beaver_api_testing_interface INTERFACE)

target_include_directories(beaver_api_testing_interface INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include/
    ${googletest_SOURCE_DIR}/googletest/include
)

target_link_libraries(beaver_api_testing_interface INTERFACE
    gtest
    gtest_main
)
