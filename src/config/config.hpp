#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

namespace glyphbird::config {

enum class ConfigKey : std::size_t { kConfigViewer, kCount };
enum class ThemeMode { kSystem, kLight, kDark };
inline constexpr std::string_view kThemeKey = "theme";

struct ConfigValues {
    std::array<std::optional<bool>, static_cast<std::size_t>(ConfigKey::kCount)> switches{};
    std::optional<ThemeMode> theme;
};

struct EffectiveConfigEntry {
    std::string_view name;
    std::string_view value;
};

[[nodiscard]] std::string_view GetKeyName(ConfigKey key);
[[nodiscard]] std::optional<ConfigKey> FindKey(std::string_view name);
[[nodiscard]] std::optional<ThemeMode> ParseThemeMode(std::string_view value) noexcept;

class Config {
public:
    explicit Config(const ConfigValues& profile);

    void ReplaceOverrides(const ConfigValues& overrides);
    [[nodiscard]] bool IsEnabled(ConfigKey key) const;
    [[nodiscard]] ThemeMode GetThemeMode() const noexcept;
    [[nodiscard]] std::vector<EffectiveConfigEntry> GetEffectiveEntries() const;

private:
    struct Values {
        std::array<bool, static_cast<std::size_t>(ConfigKey::kCount)> switches{};
        ThemeMode theme = ThemeMode::kSystem;
    };

    Values profile_values_{};
    Values effective_values_{};
};

}  // namespace glyphbird::config
