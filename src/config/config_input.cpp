#include "config_input.hpp"

#include <cstddef>
#include <format>
#include <span>
#include <stdexcept>
#include <string_view>

#include "config.hpp"
#include "utils/ini_reader.hpp"

namespace glyphbird::config {

ConfigValues DecodeConfig(std::span<const utils::IniEntry> entries, ConfigSource source) {
    ConfigValues values{};
    for (const auto& entry : entries) {
        const std::string_view key = entry.key;
        if (key == kThemeKey) {
            if (values.theme) {
                throw std::runtime_error(std::format("Line {}: duplicate config key '{}'", entry.line_number, key));
            }
            values.theme = ParseThemeMode(entry.value);
            if (!values.theme) {
                throw std::runtime_error(
                    std::format("Line {}: theme must be system, light, or dark", entry.line_number)
                );
            }
            continue;
        }
        const auto canonical_key =
            source == ConfigSource::kUserOverrides && key == "feature_flag_viewer"
                ? GetKeyName(ConfigKey::kConfigViewer)
                : key;
        const auto config_key = FindKey(canonical_key);
        if (!config_key) {
            throw std::runtime_error(std::format("Line {}: unknown config key '{}'", entry.line_number, key));
        }
        auto& value = values.switches.at(static_cast<std::size_t>(*config_key));
        if (value.has_value()) {
            throw std::runtime_error(std::format("Line {}: duplicate config key '{}'", entry.line_number, key));
        }
        if (entry.value != "true" && entry.value != "false") {
            throw std::runtime_error(std::format("Line {}: invalid value for '{}'", entry.line_number, key));
        }
        value = entry.value == "true";
    }
    return values;
}

}  // namespace glyphbird::config
