add_library(glyphbird_config STATIC config.cpp)
set_target_properties(glyphbird_config PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
