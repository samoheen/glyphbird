#pragma once

#include <functional>

#include <windows.h>

#include "config/config.hpp"

namespace glyphbird::app {

inline constexpr wchar_t kMainWindowClassName[] = L"GlyphbirdWindow";
inline constexpr UINT kActivateMainWindow = WM_APP + 2;

[[nodiscard]] int RunMainWindow(
    HINSTANCE instance,
    int show_command,
    const config::Config& settings,
    std::function<void()> reload_config
);

}  // namespace glyphbird::app
