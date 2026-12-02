#include "config.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace glyphbird::config {
namespace {

constexpr auto kConfigKeyCount = static_cast<std::size_t>(ConfigKey::kCount);
struct ThemeOption {
    ThemeMode mode = ThemeMode::kSystem;
    std::string_view name;
};
constexpr std::array kThemeOptions{
    ThemeOption{ThemeMode::kSystem, "system"},
    ThemeOption{ThemeMode::kLight, "light"},
    ThemeOption{ThemeMode::kDark, "dark"},
};

struct ConfigEntry {
    std::string_view key;
    bool enabled_by_default = false;
    std::span<const ConfigKey> dependencies;
};

constexpr std::array<ConfigEntry, kConfigKeyCount> kConfigEntries = [] {
    std::array<ConfigEntry, kConfigKeyCount> entries{};
    entries[static_cast<std::size_t>(ConfigKey::kConfigViewer)] = {"config_viewer", false, {}};
    return entries;
}();
static_assert([] {
    for (const auto& entry : kConfigEntries) {
        if (entry.key.empty()) {
            return false;
        }
    }
    return true;
}());

void ResolveDependencies(std::span<bool> values) {
    static const auto kEvaluationOrder = [] {
        std::array<std::vector<std::size_t>, kConfigKeyCount> dependents;
        std::array<std::size_t, kConfigKeyCount> remaining{};
        std::array<std::size_t, kConfigKeyCount> order{};
        std::size_t ready_count = 0;
        for (std::size_t index = 0; index < kConfigKeyCount; ++index) {
            remaining[index] = kConfigEntries[index].dependencies.size();
            for (const auto dependency : kConfigEntries[index].dependencies) {
                dependents.at(static_cast<std::size_t>(dependency)).push_back(index);
            }
            if (remaining[index] == 0) {
                order[ready_count++] = index;
            }
        }
        for (std::size_t ready = 0; ready < ready_count; ++ready) {
            for (const auto dependent : dependents[order[ready]]) {
                if (--remaining[dependent] == 0) {
                    order[ready_count++] = dependent;
                }
            }
        }
        if (ready_count != kConfigKeyCount) {
            throw std::logic_error("Cycle in config dependencies");
        }
        return order;
    }();

    const auto is_enabled = [values](ConfigKey key) { return values[static_cast<std::size_t>(key)]; };
    for (const auto index : kEvaluationOrder) {
        values[index] = values[index] && std::ranges::all_of(kConfigEntries[index].dependencies, is_enabled);
    }
}

std::string_view ThemeModeName(ThemeMode mode) {
    const auto entry = std::ranges::find(kThemeOptions, mode, &ThemeOption::mode);
    if (entry == kThemeOptions.end()) {
        throw std::logic_error("Unknown theme mode");
    }
    return entry->name;
}

}  // namespace

std::string_view GetKeyName(ConfigKey key) { return kConfigEntries.at(static_cast<std::size_t>(key)).key; }

std::optional<ConfigKey> FindKey(std::string_view name) {
    static const auto kKeys = [] {
        std::unordered_map<std::string_view, ConfigKey> keys;
        for (std::size_t index = 0; index < kConfigKeyCount; ++index) {
            if (!keys.emplace(kConfigEntries[index].key, static_cast<ConfigKey>(index)).second) {
                throw std::logic_error(std::format("Duplicate config key '{}'", kConfigEntries[index].key));
            }
        }
        return keys;
    }();

    const auto entry = kKeys.find(name);
    if (entry == kKeys.end()) {
        return std::nullopt;
    }
    return entry->second;
}

std::optional<ThemeMode> ParseThemeMode(std::string_view value) noexcept {
    const auto entry = std::ranges::find(kThemeOptions, value, &ThemeOption::name);
    if (entry == kThemeOptions.end()) {
        return std::nullopt;
    }
    return entry->mode;
}

Config::Config(const ConfigValues& profile) {
    for (std::size_t index = 0; index < kConfigKeyCount; ++index) {
        profile_values_.switches[index] = profile.switches[index].value_or(kConfigEntries[index].enabled_by_default);
    }
    profile_values_.theme = profile.theme.value_or(ThemeMode::kSystem);
    ReplaceOverrides({});
}

void Config::ReplaceOverrides(const ConfigValues& overrides) {
    Values values{};
    for (std::size_t index = 0; index < kConfigKeyCount; ++index) {
        values.switches[index] = overrides.switches[index].value_or(profile_values_.switches[index]);
    }
    values.theme = overrides.theme.value_or(profile_values_.theme);
    ResolveDependencies(values.switches);
    effective_values_ = values;
}

bool Config::IsEnabled(ConfigKey key) const { return effective_values_.switches.at(static_cast<std::size_t>(key)); }

ThemeMode Config::GetThemeMode() const noexcept { return effective_values_.theme; }

std::vector<EffectiveConfigEntry> Config::GetEffectiveEntries() const {
    std::vector<EffectiveConfigEntry> entries;
    entries.reserve(kConfigKeyCount + 1);
    for (std::size_t index = 0; index < kConfigKeyCount; ++index) {
        entries.push_back({kConfigEntries[index].key, effective_values_.switches[index] ? "true" : "false"});
    }
    entries.push_back({kThemeKey, ThemeModeName(effective_values_.theme)});
    return entries;
}

}  // namespace glyphbird::config
