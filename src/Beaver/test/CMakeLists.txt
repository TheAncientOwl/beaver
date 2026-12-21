add_executable(unit_tests__beaver_application
    ApplicationTest.cpp
)

target_include_directories(unit_tests__beaver_application PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../Views/Filters
    ${CMAKE_CURRENT_SOURCE_DIR}/../Views/LogsTable
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(unit_tests__beaver_application PRIVATE
    gtest_main
    external_imgui
    beaver_common_interface
    beaver_common_impl
    beaver_application_data_interface
    beaver_application_data_impl
    beaver_api_interface
    beaver_api_impl
    graphite_common_interface
    graphite_common_impl
    beaver_sentinel_plugin__logs_interface
    beaver_sentinel_plugin__logs
    beaver_app
)

set_target_properties(unit_tests__beaver_application PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

include(GoogleTest)
gtest_discover_tests(unit_tests__beaver_application
    DISCOVERY_MODE PRE_TEST
    DISCOVERY_TIMEOUT 60
    PROPERTIES LABELS "unit;beaver-application"
)
