# --- Plugin Tests ---
add_executable(test__beaver_logs_plugin__regex_tagged_text_file
    PluginTest.cpp
)

target_link_libraries(test__beaver_logs_plugin__regex_tagged_text_file PUBLIC
    external_imgui

    beaver_api_testing_interface

    beaver_logs_plugin__regex_tagged_text_file_interface
    beaver_logs_plugin__regex_tagged_text_file
)

# --- SQLiteStorage Unit Tests ---
include(FetchContent)
FetchContent_Declare(
  googletest
  SYSTEM
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.18.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(unit_tests__beaver_logs_plugin__regex_tagged_text_file_sqlite_storage
    SQLiteStorageTest.cpp
    ../src/Data.cpp
    ../src/SQLite/SQLiteStorage.cpp
)

target_include_directories(unit_tests__beaver_logs_plugin__regex_tagged_text_file_sqlite_storage PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../src
)

target_link_libraries(unit_tests__beaver_logs_plugin__regex_tagged_text_file_sqlite_storage PRIVATE
    gtest_main
    beaver_logs_plugin__regex_tagged_text_file_interface
    beaver_logs_plugin__regex_tagged_text_file
)

# Fix 1: Apply the bin directory to BOTH executables
set_target_properties(
    test__beaver_logs_plugin__regex_tagged_text_file 
    unit_tests__beaver_logs_plugin__regex_tagged_text_file_sqlite_storage
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

if(WIN32)
    add_custom_command(TARGET test__beaver_logs_plugin__regex_tagged_text_file POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_BINARY_DIR}/bin/plugins/logs/$<TARGET_FILE_NAME:beaver_logs_plugin__regex_tagged_text_file>"
            $<TARGET_FILE_DIR:test__beaver_logs_plugin__regex_tagged_text_file>
        COMMENT "Copying RegexTaggedTextFile plugin DLL from plugins/logs to test binary directory"
    )
endif()

include(GoogleTest)
gtest_discover_tests(test__beaver_logs_plugin__regex_tagged_text_file
    DISCOVERY_MODE PRE_TEST
    DISCOVERY_TIMEOUT 60
)
gtest_discover_tests(unit_tests__beaver_logs_plugin__regex_tagged_text_file_sqlite_storage
    DISCOVERY_MODE PRE_TEST
    DISCOVERY_TIMEOUT 60
)
