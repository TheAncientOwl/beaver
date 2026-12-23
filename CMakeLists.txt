cmake_minimum_required(VERSION 3.25)

# --- 1. Project Setup ---
# Define project and languages first. 
# On Apple, we need OBJC/OBJCXX for Metal and Cocoa.
if(APPLE)
    project(Beaver LANGUAGES C CXX OBJC OBJCXX)
else()
    project(Beaver LANGUAGES C CXX)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(BEAVER_ENABLE_IMGUI_TEST_ENGINE
    "Build Beaver with Dear ImGui Test Engine support" OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

if (MSVC)
    add_compile_options("/Zc:twoPhase-")
endif()

if(WIN32)
    set(BEAVER_USER_HOME "$ENV{USERPROFILE}")
    if(NOT BEAVER_USER_HOME)
        set(BEAVER_USER_HOME "$ENV{HOMEDRIVE}$ENV{HOMEPATH}")
    endif()
else()
    set(BEAVER_USER_HOME "$ENV{HOME}")
endif()

if(NOT BEAVER_USER_HOME)
    set(BEAVER_USER_HOME "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

set(BEAVER_PLUGIN_INSTALL_DIR "${BEAVER_USER_HOME}/.beaver/plugins/logs")

# Compiler compatibility fixes
if (WIN32 AND NOT MSVC)
    add_compile_definitions(O_NONBLOCK=0)
endif()

if(WIN32)
    add_compile_definitions(_WIN32_WINNT=0x0602 WINVER=0x0602)
endif()

# --- Enable CTest/Testing ---
enable_testing()

# --- 2. Build Logic & Subdirectories ---
include(project/cmake/compile-options.cmake)
include(project/cmake/precompiled-headers.cmake)

add_subdirectory(external)
add_subdirectory(src)

# --- 3. Executable Configuration ---
set(BEAVER_SOURCES src/main.cpp)

if(APPLE)
    # Define the icon as a resource
    set(MACOS_ICON ${CMAKE_SOURCE_DIR}/assets/icons/beaver725x725.icns)

    # Adding the icon to the executable sources tells CMake it's part of the bundle
    add_executable(beaver MACOSX_BUNDLE ${BEAVER_SOURCES} ${MACOS_ICON})

    set_target_properties(beaver PROPERTIES
        MACOSX_BUNDLE_ICON_FILE beaver725x725.icns
        RESOURCE "${MACOS_ICON}"
    )
elseif(WIN32)
    set(WINDOWS_ICON_RESOURCE ${CMAKE_SOURCE_DIR}/assets/icons/beaver.rc)
    add_executable(beaver ${BEAVER_SOURCES} ${WINDOWS_ICON_RESOURCE})
else()
    add_executable(beaver ${BEAVER_SOURCES})
endif()

# --- 4. Target Properties & Linking ---
target_compile_definitions(beaver PRIVATE
    $<$<CONFIG:Release>:GRAPHITE_NO_LOGGER>
    $<$<BOOL:${BEAVER_ENABLE_IMGUI_TEST_ENGINE}>:BEAVER_ENABLE_IMGUI_TEST_ENGINE>
)

# Set output directories
set_target_properties(beaver PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

if(APPLE)
    set_target_properties(beaver PROPERTIES
        BUILD_WITH_INSTALL_RPATH TRUE
        INSTALL_RPATH "@executable_path/../Frameworks"
    )
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set_target_properties(beaver PROPERTIES
        BUILD_WITH_INSTALL_RPATH TRUE
        INSTALL_RPATH "$ORIGIN"
    )
endif()

target_link_libraries(beaver PRIVATE
    project_compile_options
    beaver_app
    $<$<BOOL:${BEAVER_ENABLE_IMGUI_TEST_ENGINE}>:beaver_ui_tests>
    $<$<BOOL:${MINGW}>:stdc++exp>
)

if(BEAVER_ENABLE_IMGUI_TEST_ENGINE)
    target_include_directories(beaver PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_definitions(beaver PRIVATE
        BEAVER_UI_TEST_DUMMY_PLUGIN_PATH="$<TARGET_FILE:beaver_logs_plugin__dummy_plugin>"
    )
    add_dependencies(beaver beaver_logs_plugin__dummy_plugin)

    if(APPLE)
        set(BEAVER_UI_TEST_WORKING_DIRECTORY "$<TARGET_FILE_DIR:beaver>/../Resources")
    else()
        set(BEAVER_UI_TEST_WORKING_DIRECTORY "$<TARGET_FILE_DIR:beaver>")
    endif()

    add_test(
        NAME BeaverUIAutomation.Smoke
        COMMAND ${CMAKE_COMMAND}
            -DBEAVER_EXECUTABLE=$<TARGET_FILE:beaver>
            -DBEAVER_DUMMY_PLUGIN=$<TARGET_FILE:beaver_logs_plugin__dummy_plugin>
            -DBEAVER_TEST_HOME=${CMAKE_BINARY_DIR}/ui-test-home
            -DBEAVER_WORKING_DIRECTORY=${BEAVER_UI_TEST_WORKING_DIRECTORY}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/project/cmake/run-ui-tests.cmake
    )
    set_tests_properties(BeaverUIAutomation.Smoke PROPERTIES
        LABELS "beaver-application;ui"
        TIMEOUT 300
    )
endif()

# --- 5. Asset & Shared Library Bundling ---
if(APPLE)
    # Assets for macOS Bundle and native script execution for dylibs (targeting Frameworks)
    add_custom_command(TARGET beaver POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:beaver>/../Resources/assets
        COMMAND ${CMAKE_COMMAND} -E echo "Copying shared libraries into bundle Frameworks..."
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:beaver>/../Frameworks
        COMMAND ${CMAKE_COMMAND} -D"BIN_DIR=${CMAKE_BINARY_DIR}/bin" -D"TARGET_DIR=$<TARGET_FILE_DIR:beaver>/../Frameworks" -P "${CMAKE_CURRENT_SOURCE_DIR}/project/cmake/bundle-dylibs.cmake"
        COMMENT "Bundling assets and dylibs for macOS"
    )
else()
    # Base assets for Windows/Linux (copies to the folder where the .exe lives)
    add_custom_command(TARGET beaver POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:beaver>/assets
        COMMENT "Copying assets to executable directory"
    )

    # Copy GCC/MinGW runtime DLLs for Windows local runs
    if(WIN32 AND MINGW)
        add_custom_command(TARGET beaver POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<SHELL_PATH:${CMAKE_CXX_COMPILER}>/../libstdc++-6.dll"
                "$<SHELL_PATH:${CMAKE_CXX_COMPILER}>/../libgcc_s_seh-1.dll"
                "$<SHELL_PATH:${CMAKE_CXX_COMPILER}>/../libwinpthread-1.dll"
                $<TARGET_FILE_DIR:beaver>
            COMMENT "Copying GCC runtime DLLs to binary directory"
        )
    endif()
endif()
