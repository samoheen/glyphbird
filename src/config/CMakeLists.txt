add_library(glyphbird_config STATIC config.cpp config_input.cpp)
target_include_directories(glyphbird_config PRIVATE "${PROJECT_SOURCE_DIR}/src")
set_target_properties(glyphbird_config PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
