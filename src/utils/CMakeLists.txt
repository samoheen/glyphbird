add_library(glyphbird_utils STATIC ini_reader.cpp logger.cpp utf8.cpp)
target_compile_definitions(glyphbird_utils PUBLIC $<$<CONFIG:Debug>:GLYPHBIRD_DEBUG_LOGGING>)
set_target_properties(glyphbird_utils PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
