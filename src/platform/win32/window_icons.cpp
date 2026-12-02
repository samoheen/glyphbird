#include "window_icons.hpp"

#include <utility>

#include <windows.h>

#include <commctrl.h>

#include "resources/resource.h"

namespace glyphbird::win32 {
namespace {

Icon LoadAppIcon(HINSTANCE instance, int width_metric, int height_metric, UINT dpi) noexcept {
    HICON icon = nullptr;
    const auto result = LoadIconWithScaleDown(
        instance,
        MAKEINTRESOURCEW(IDI_GLYPHBIRD),
        GetSystemMetricsForDpi(width_metric, dpi),
        GetSystemMetricsForDpi(height_metric, dpi),
        &icon
    );
    return {SUCCEEDED(result) ? icon : nullptr, DestroyIcon};
}

void SetIcon(HWND window, WPARAM kind, Icon& current, Icon replacement) noexcept {
    if (replacement) {
        SendMessageW(window, WM_SETICON, kind, reinterpret_cast<LPARAM>(replacement.get()));
        current = std::move(replacement);
    }
}

}  // namespace

Icon LoadSmallAppIcon(HINSTANCE instance, UINT dpi) noexcept {
    return LoadAppIcon(instance, SM_CXSMICON, SM_CYSMICON, dpi);
}

void WindowIcons::Update(HWND window, UINT dpi) noexcept {
    const auto instance = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(window, GWLP_HINSTANCE));
    SetIcon(window, ICON_SMALL, small_, LoadSmallAppIcon(instance, dpi));
    SetIcon(window, ICON_BIG, large_, LoadAppIcon(instance, SM_CXICON, SM_CYICON, dpi));
}

}  // namespace glyphbird::win32
