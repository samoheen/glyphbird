add_subdirectory(unit)

option(GLYPHBIRD_FUNCTIONAL_TESTS "Enable Python functional tests" ON)
if(GLYPHBIRD_FUNCTIONAL_TESTS)
    add_subdirectory(functional)
endif()
