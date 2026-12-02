#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace glyphbird::utils {

struct IniEntry {
    std::string key;
    std::string value;
    std::size_t line_number = 0;
};

using IniEntries = std::vector<IniEntry>;

// Reads the flat key=value form of INI in source order.
[[nodiscard]] IniEntries ParseIni(std::string_view text);
// A missing file returns nullopt; an empty file returns an empty list.
[[nodiscard]] std::optional<IniEntries> ReadIniFile(const std::filesystem::path& path);

}  // namespace glyphbird::utils
