find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)

execute_process(
    COMMAND "${Python3_EXECUTABLE}" -c "import pytest"
    RESULT_VARIABLE pytest_result
    ERROR_QUIET
)
if(NOT pytest_result STREQUAL "0")
    message(FATAL_ERROR
        "Install tests/functional/requirements.txt with ${Python3_EXECUTABLE} -m pip, "
        "or configure with -DGLYPHBIRD_FUNCTIONAL_TESTS=OFF to run only C++ unit tests."
    )
endif()

add_test(NAME glyphbird.functional
    COMMAND "${Python3_EXECUTABLE}" -B -m pytest -q -p no:cacheprovider
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "--glyphbird-exe=$<TARGET_FILE:glyphbird>"
        "--glyphbird-profile=${GLYPHBIRD_CONFIG_PROFILE}"
)
set_tests_properties(glyphbird.functional PROPERTIES LABELS functional TIMEOUT 120 RESOURCE_LOCK glyphbird_desktop)
