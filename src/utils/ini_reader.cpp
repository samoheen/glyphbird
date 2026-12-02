#include "ini_reader.hpp"

#include <cstddef>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <istream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace glyphbird::utils {
namespace {

constexpr std::string_view kUtf8Bom = "\xEF\xBB\xBF";

std::string_view Trim(std::string_view text) {
    constexpr std::string_view kWhitespace = " \t\r";
    const auto start = text.find_first_not_of(kWhitespace);
    if (start == std::string_view::npos) {
        return {};
    }
    return text.substr(start, text.find_last_not_of(kWhitespace) - start + 1);
}

IniEntries ReadIni(std::istream& input) {
    IniEntries entries;
    std::size_t line_number = 0;
    for (std::string buffer; std::getline(input, buffer);) {
        ++line_number;
        std::string_view line = buffer;
        if (line_number == 1 && line.starts_with(kUtf8Bom)) {
            line.remove_prefix(kUtf8Bom.size());
        }
        line = Trim(line);
        if (line.empty() || line.starts_with('#') || line.starts_with(';')) {
            continue;
        }

        const auto separator = line.find('=');
        if (separator == std::string_view::npos) {
            throw std::runtime_error(std::format("Line {}: expected key=value", line_number));
        }
        const auto key = Trim(line.substr(0, separator));
        const auto value = Trim(line.substr(separator + 1));
        if (key.empty()) {
            throw std::runtime_error(std::format("Line {}: empty INI key", line_number));
        }
        entries.push_back({std::string(key), std::string(value), line_number});
    }
    if (!input.eof() || input.bad()) {
        throw std::runtime_error("Could not read INI data");
    }
    return entries;
}

}  // namespace

IniEntries ParseIni(std::string_view text) {
    std::istringstream input{std::string(text)};
    return ReadIni(input);
}

std::optional<IniEntries> ReadIniFile(const std::filesystem::path& path) {
    if (path.empty()) {
        return std::nullopt;
    }
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        if (!std::filesystem::exists(path)) {
            return std::nullopt;
        }
        throw std::runtime_error("Could not open the INI file");
    }
    return ReadIni(input);
}

}  // namespace glyphbird::utils
