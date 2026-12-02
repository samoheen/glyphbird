#pragma once

#include <filesystem>
#include <string_view>

#include <windows.h>

#include "utils/ini_reader.hpp"

namespace glyphbird::win32 {

struct ConfigOverridePaths {
    std::filesystem::path current;
    std::filesystem::path legacy;
};

// The returned view borrows the resource data from instance.
[[nodiscard]] std::string_view LoadBuiltInConfig(HINSTANCE instance);
[[nodiscard]] ConfigOverridePaths GetConfigOverridePaths(std::string_view profile);
[[nodiscard]] utils::IniEntries ReadConfigOverrides(const ConfigOverridePaths& paths);

}  // namespace glyphbird::win32
