#pragma once

#include <span>

#include "config.hpp"
#include "utils/ini_reader.hpp"

namespace glyphbird::config {

enum class ConfigSource { kBuiltInProfile, kUserOverrides };

[[nodiscard]] ConfigValues DecodeConfig(std::span<const utils::IniEntry> entries, ConfigSource source);

}  // namespace glyphbird::config
