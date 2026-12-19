add_executable(test__beaver_logs_plugin__text__regex_tags__v4
    PluginTest.cpp
)

target_link_libraries(test__beaver_logs_plugin__text__regex_tags__v4 PUBLIC
    external_imgui

    beaver_api_testing_interface

    beaver_logs_plugin__text__regex_tags__v4_interface
    beaver_logs_plugin__text__regex_tags__v4
)

set_target_properties(test__beaver_logs_plugin__text__regex_tags__v4 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

if(WIN32)
    add_custom_command(TARGET test__beaver_logs_plugin__text__regex_tags__v4 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_BINARY_DIR}/bin/plugins/logs/$<TARGET_FILE_NAME:beaver_logs_plugin__text__regex_tags__v4>"
            $<TARGET_FILE_DIR:test__beaver_logs_plugin__text__regex_tags__v4>
        COMMENT "Copying V4 plugin DLL from plugins/logs to test binary directory"
    )
endif()

include(GoogleTest)
gtest_discover_tests(test__beaver_logs_plugin__text__regex_tags__v4
    DISCOVERY_MODE PRE_TEST
)
