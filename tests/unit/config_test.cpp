#include <algorithm>
#include <array>
#include <stdexcept>
#include <string_view>

#include <gtest/gtest.h>

#include "config/config.hpp"
#include "config/config_input.hpp"
#include "utils/ini_reader.hpp"

namespace glyphbird::config {
namespace {

TEST(ConfigTest, FallsBackToSchemaDefaults) {
    const Config config{ConfigValues{}};

    EXPECT_FALSE(config.IsEnabled(ConfigKey::kConfigViewer));
    EXPECT_EQ(config.GetThemeMode(), ThemeMode::kSystem);
}

TEST(ConfigTest, ReplacesOverridesAndRestoresOmittedProfileValues) {
    const auto
        profile = DecodeConfig(utils::ParseIni("config_viewer=true\ntheme=light"), ConfigSource::kBuiltInProfile);
    Config config(profile);

    config.ReplaceOverrides(
        DecodeConfig(utils::ParseIni("config_viewer=false\ntheme=dark"), ConfigSource::kUserOverrides)
    );
    EXPECT_FALSE(config.IsEnabled(ConfigKey::kConfigViewer));
    EXPECT_EQ(config.GetThemeMode(), ThemeMode::kDark);

    config.ReplaceOverrides(DecodeConfig(utils::ParseIni("theme=system"), ConfigSource::kUserOverrides));
    EXPECT_TRUE(config.IsEnabled(ConfigKey::kConfigViewer));
    EXPECT_EQ(config.GetThemeMode(), ThemeMode::kSystem);

    config.ReplaceOverrides({});
    EXPECT_TRUE(config.IsEnabled(ConfigKey::kConfigViewer));
    EXPECT_EQ(config.GetThemeMode(), ThemeMode::kLight);
}

TEST(ConfigTest, ListsEffectiveValuesUsingIniNames) {
    Config config{ConfigValues{}};
    config.ReplaceOverrides(
        DecodeConfig(utils::ParseIni("config_viewer=true\ntheme=dark"), ConfigSource::kUserOverrides)
    );

    const auto entries = config.GetEffectiveEntries();
    const auto viewer = std::ranges::find(entries, std::string_view{"config_viewer"}, &EffectiveConfigEntry::name);
    ASSERT_NE(viewer, entries.end());
    EXPECT_EQ(viewer->value, "true");
    const auto theme = std::ranges::find(entries, std::string_view{"theme"}, &EffectiveConfigEntry::name);
    ASSERT_NE(theme, entries.end());
    EXPECT_EQ(theme->value, "dark");
}

TEST(ConfigDecodingTest, AcceptsLegacyViewerKeyOnlyInUserOverrides) {
    const auto entries = utils::ParseIni("feature_flag_viewer=true");
    Config config{ConfigValues{}};
    config.ReplaceOverrides(DecodeConfig(entries, ConfigSource::kUserOverrides));

    EXPECT_TRUE(config.IsEnabled(ConfigKey::kConfigViewer));
    EXPECT_THROW(static_cast<void>(DecodeConfig(entries, ConfigSource::kBuiltInProfile)), std::runtime_error);
}

TEST(ConfigDecodingTest, RejectsDuplicatesAndInvalidValues) {
    constexpr std::array<std::string_view, 5> kInvalidOverrides{
        "config_viewer=true\nfeature_flag_viewer=false",
        "theme=system\ntheme=light",
        "theme=invalid",
        "config_viewer=yes",
        "unknown_key=true",
    };
    for (const auto text : kInvalidOverrides) {
        SCOPED_TRACE(text);
        EXPECT_THROW(
            static_cast<void>(DecodeConfig(utils::ParseIni(text), ConfigSource::kUserOverrides)),
            std::runtime_error
        );
    }
}

}  // namespace
}  // namespace glyphbird::config
