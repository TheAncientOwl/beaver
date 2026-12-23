if(NOT DEFINED BEAVER_EXECUTABLE OR
   NOT DEFINED BEAVER_DUMMY_PLUGIN OR
   NOT DEFINED BEAVER_TEST_HOME OR
   NOT DEFINED BEAVER_WORKING_DIRECTORY)
    message(FATAL_ERROR
        "BEAVER_EXECUTABLE, BEAVER_DUMMY_PLUGIN, BEAVER_TEST_HOME, and "
        "BEAVER_WORKING_DIRECTORY are required")
endif()

file(REMOVE_RECURSE "${BEAVER_TEST_HOME}")
get_filename_component(dummy_plugin_name "${BEAVER_DUMMY_PLUGIN}" NAME)
file(MAKE_DIRECTORY "${BEAVER_TEST_HOME}/.beaver/plugins/logs")
file(COPY_FILE "${BEAVER_DUMMY_PLUGIN}"
    "${BEAVER_TEST_HOME}/.beaver/plugins/logs/${dummy_plugin_name}")

execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env
        "HOME=${BEAVER_TEST_HOME}"
        "${BEAVER_EXECUTABLE}" --ui-test-home "${BEAVER_TEST_HOME}" --ui-tests beaver
    WORKING_DIRECTORY "${BEAVER_WORKING_DIRECTORY}"
    RESULT_VARIABLE test_result
)

file(REMOVE_RECURSE "${BEAVER_TEST_HOME}")

if(NOT test_result EQUAL 0)
    message(FATAL_ERROR "Beaver UI automation failed with exit code ${test_result}")
endif()
