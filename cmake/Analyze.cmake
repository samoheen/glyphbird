cmake_minimum_required(VERSION 3.20)

set(compile_database "${BUILD_DIR}/compile_commands.json")
if(NOT EXISTS "${compile_database}")
    message(FATAL_ERROR "Missing ${compile_database}. Configure a Ninja build with CMAKE_EXPORT_COMPILE_COMMANDS=ON.")
endif()

find_program(clang_tidy NAMES clang-tidy REQUIRED)
find_program(cppcheck NAMES cppcheck HINTS "$ENV{ProgramFiles}/Cppcheck" REQUIRED)

# CMake can include RC compiler invocations in its compilation database.
file(READ "${compile_database}" database)
string(JSON command_count LENGTH "${database}")
set(sources)
if(command_count GREATER 0)
    math(EXPR last_command "${command_count} - 1")
    foreach(index RANGE ${last_command})
        string(JSON command GET "${database}" ${index})
        string(JSON source GET "${command}" file)
        string(TOLOWER "${source}" lowercase_source)
        if(lowercase_source MATCHES "\\.(c|cc|cpp|cxx|c[+][+]|cppm|ccm|cxxm|c[+][+]m|ixx)$")
            string(JSON directory GET "${command}" directory)
            get_filename_component(source "${source}" ABSOLUTE BASE_DIR "${directory}")
            list(APPEND sources "${source}")
        endif()
    endforeach()
endif()
if(NOT sources)
    message(FATAL_ERROR "No C or C++ files in ${compile_database}.")
endif()
list(REMOVE_DUPLICATES sources)

set(clang_tidy_failed OFF)
foreach(source IN LISTS sources)
    message(STATUS "clang-tidy: ${source}")
    execute_process(
        COMMAND "${clang_tidy}" -p "${BUILD_DIR}" "--warnings-as-errors=*" "${source}"
        RESULT_VARIABLE result
    )
    if(NOT result STREQUAL "0")
        set(clang_tidy_failed ON)
    endif()
endforeach()

set(cppcheck_platform win64)
if(POINTER_SIZE EQUAL 4)
    set(cppcheck_platform win32W)
endif()
set(cppcheck_libraries --library=windows)
if(BUILD_TESTING)
    list(APPEND cppcheck_libraries --library=googletest)
endif()
message(STATUS "Cppcheck (${cppcheck_platform})")
execute_process(
    COMMAND "${cppcheck}"
        "--project=${compile_database}"
        "--platform=${cppcheck_platform}"
        ${cppcheck_libraries}
        --enable=warning,style,performance,portability
        --suppress=missingIncludeSystem
        --error-exitcode=1
    RESULT_VARIABLE cppcheck_result
)

if(clang_tidy_failed OR NOT cppcheck_result STREQUAL "0")
    message(FATAL_ERROR "Static analysis failed (clang-tidy failed: ${clang_tidy_failed}, Cppcheck exit: ${cppcheck_result}).")
endif()
