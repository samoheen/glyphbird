#pragma once

#include <string>

#include <windows.h>

#include "config/config.hpp"
#include "platform/win32/window_icons.hpp"
#include "platform/win32/window_theme.hpp"

namespace glyphbird::app {

struct ConfigViewer {
    const win32::WindowTheme& theme;
    HWND window = nullptr;
    win32::WindowIcons icons{};
};

[[nodiscard]] bool IsConfigViewerEnabled(const config::Config& settings);

void ShowConfigViewer(
    HINSTANCE instance,
    HWND owner,
    ConfigViewer& viewer,
    const std::wstring& title,
    const config::Config& settings
);
void RefreshConfigViewer(HWND dialog, const config::Config& settings);

}  // namespace glyphbird::app
