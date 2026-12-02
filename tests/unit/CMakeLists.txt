include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

set(BUILD_GMOCK OFF)
set(INSTALL_GTEST OFF)
FetchContent_Declare(googletest
    URL https://codeload.github.com/google/googletest/zip/refs/tags/v1.18.0
    URL_HASH SHA256=63b9c77751a5b8f492486005f67533fdc58682b67476fcb91650be5958d5195a
    DOWNLOAD_NAME googletest-v1.18.0.zip
)
FetchContent_MakeAvailable(googletest)
set_target_properties(gtest gtest_main PROPERTIES EXPORT_COMPILE_COMMANDS OFF)

add_executable(glyphbird_unit_tests config_test.cpp ini_reader_test.cpp)
set_target_properties(glyphbird_unit_tests PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
target_include_directories(glyphbird_unit_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(glyphbird_unit_tests PRIVATE glyphbird_config glyphbird_utils GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(glyphbird_unit_tests
    DISCOVERY_MODE PRE_TEST
    PROPERTIES LABELS unit TIMEOUT 10
)
