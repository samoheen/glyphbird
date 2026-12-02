cmake_minimum_required(VERSION 3.20)
project(Glyphbird VERSION 0.1.0 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "Glyphbird requires Windows.")
endif()

enable_language(RC)

set(GLYPHBIRD_CONFIG_PROFILE "default" CACHE STRING "Built-in configuration profile")
set(config_profile_file "${CMAKE_CURRENT_SOURCE_DIR}/config/profiles/${GLYPHBIRD_CONFIG_PROFILE}.ini")
if(NOT GLYPHBIRD_CONFIG_PROFILE MATCHES "^[a-z][a-z0-9_-]*$" OR NOT EXISTS "${config_profile_file}")
    message(FATAL_ERROR "Unknown Glyphbird config profile: ${GLYPHBIRD_CONFIG_PROFILE}")
endif()

configure_file(src/resources/build_metadata.rc.in build_metadata.rc @ONLY)
set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/build_metadata.rc" PROPERTIES
    OBJECT_DEPENDS "${config_profile_file}"
)

add_subdirectory(src/config)
add_subdirectory(src/utils)

set_source_files_properties(src/resources/glyphbird.rc PROPERTIES
    OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/resources/glyphbird.ico"
)

add_executable(glyphbird WIN32
    src/app/main.cpp
    src/app/main_window.cpp
    src/app/config_viewer.cpp
    src/di/app_component.cpp
    src/platform/win32/config_files.cpp
    src/platform/win32/popup_menu.cpp
    src/platform/win32/resource_strings.cpp
    src/platform/win32/single_instance.cpp
    src/platform/win32/tray_icon.cpp
    src/platform/win32/window_icons.cpp
    src/platform/win32/window_theme.cpp
    src/resources/glyphbird.rc
    "${CMAKE_CURRENT_BINARY_DIR}/build_metadata.rc"
)
set_target_properties(glyphbird PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
target_include_directories(glyphbird PRIVATE src)
target_compile_definitions(glyphbird PRIVATE
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
    GLYPHBIRD_CONFIG_PROFILE="${GLYPHBIRD_CONFIG_PROFILE}"
)
target_link_libraries(glyphbird PRIVATE glyphbird_config glyphbird_utils advapi32 comctl32 dwmapi gdi32 shell32 user32)
set(app_manifest "${CMAKE_CURRENT_SOURCE_DIR}/src/resources/glyphbird.manifest")
target_link_options(glyphbird PRIVATE "LINKER:/MANIFEST:EMBED" "LINKER:/MANIFESTINPUT:${app_manifest}")
set_property(TARGET glyphbird APPEND PROPERTY LINK_DEPENDS "${app_manifest}")

if(GLYPHBIRD_CONFIG_PROFILE STREQUAL "nightly"
    AND CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo"
    AND CMAKE_MSVC_RUNTIME_LIBRARY STREQUAL "MultiThreaded"
    AND CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64"
    AND CMAKE_VERSION VERSION_GREATER_EQUAL "4.3")
    include(cmake/NightlyPackaging.cmake)
endif()

option(BUILD_TESTING "Enable Glyphbird tests" OFF)

add_custom_target(analyze
    COMMAND "${CMAKE_COMMAND}"
        "-DBUILD_DIR=${CMAKE_CURRENT_BINARY_DIR}"
        "-DPOINTER_SIZE=${CMAKE_SIZEOF_VOID_P}"
        "-DBUILD_TESTING=${BUILD_TESTING}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Analyze.cmake"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    USES_TERMINAL
    VERBATIM
)

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
