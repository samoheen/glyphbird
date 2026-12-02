#include <cstdlib>
#include <exception>
#include <format>
#include <string_view>

#include <windows.h>

#include "config/config.hpp"
#include "config/config_input.hpp"
#include "di/app_component.hpp"
#include "main_window.hpp"
#include "platform/win32/config_files.hpp"
#include "platform/win32/single_instance.hpp"
#include "utils/ini_reader.hpp"
#include "utils/logger.hpp"

namespace {

constexpr std::string_view kConfigProfile = GLYPHBIRD_CONFIG_PROFILE;
constexpr wchar_t kInstanceMutexName[] = L"Local\\Glyphbird.SingleInstance";

void ReloadConfig(glyphbird::config::Config& config, const glyphbird::win32::ConfigOverridePaths& paths) {
    try {
        const auto entries = glyphbird::win32::ReadConfigOverrides(paths);
        config.ReplaceOverrides(
            glyphbird::config::DecodeConfig(entries, glyphbird::config::ConfigSource::kUserOverrides)
        );
    } catch (const std::exception& error) {
        glyphbird::utils::Logger::e("config", "Config overrides rejected", error);
    }

#ifdef GLYPHBIRD_DEBUG_LOGGING
    constexpr auto kLoggedKey = glyphbird::config::ConfigKey::kConfigViewer;
    const auto message = std::format("{}={}", glyphbird::config::GetKeyName(kLoggedKey), config.IsEnabled(kLoggedKey));
    glyphbird::utils::Logger::d("config", message);
#endif
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show_command) try {
    const glyphbird::win32::SingleInstance
        single_instance(kInstanceMutexName, glyphbird::app::kMainWindowClassName, glyphbird::app::kActivateMainWindow);
    if (!single_instance.IsPrimary()) {
        return EXIT_SUCCESS;
    }
    const auto profile = glyphbird::config::DecodeConfig(
        glyphbird::utils::ParseIni(glyphbird::win32::LoadBuiltInConfig(instance)),
        glyphbird::config::ConfigSource::kBuiltInProfile
    );
    glyphbird::di::AppComponent app(profile);
    const auto paths = glyphbird::win32::GetConfigOverridePaths(kConfigProfile);
    const auto reload_config = [&config = app.GetConfig(), &paths] { ReloadConfig(config, paths); };
    return glyphbird::app::RunMainWindow(instance, show_command, app.GetConfig(), reload_config);
} catch (const std::exception& error) {
    glyphbird::utils::Logger::e("startup", "Startup failed", error);
    return EXIT_FAILURE;
}
