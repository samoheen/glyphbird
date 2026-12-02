#include "window_theme.hpp"

#include <array>
#include <cstring>
#include <stdexcept>
#include <utility>

#include <windows.h>

#include <dwmapi.h>

#include "config/config.hpp"
#include "resources/resource.h"

namespace glyphbird::win32 {
namespace {

bool IsSystemAppThemeDark() noexcept {
    constexpr wchar_t kPersonalizeKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
    DWORD use_light_theme = 0;
    DWORD size = sizeof(use_light_theme);
    const auto status = RegGetValueW(
        HKEY_CURRENT_USER,
        kPersonalizeKey,
        L"AppsUseLightTheme",
        RRF_RT_REG_DWORD,
        nullptr,
        &use_light_theme,
        &size
    );
    return status == ERROR_SUCCESS && use_light_theme == 0;
}

constexpr COLORREF ToColorRef(DWORD rgb) noexcept { return RGB(rgb >> 16, rgb >> 8, rgb); }

}  // namespace

WindowTheme::WindowTheme(HINSTANCE instance)
    : light_(LoadPalette(instance, IDR_LIGHT_PALETTE)), dark_(LoadPalette(instance, IDR_DARK_PALETTE)) {}

WindowTheme::Palette WindowTheme::LoadPalette(HINSTANCE instance, WORD resource_id) {
    std::array<DWORD, 2> colors{};
    const HRSRC resource = FindResourceW(instance, MAKEINTRESOURCEW(resource_id), RT_RCDATA);
    if (resource == nullptr || SizeofResource(instance, resource) != sizeof(colors)) {
        throw std::runtime_error("Invalid window palette resource");
    }
    const void* data = LockResource(LoadResource(instance, resource));
    if (data == nullptr) {
        throw std::runtime_error("Could not load the window palette resource");
    }
    std::memcpy(colors.data(), data, sizeof(colors));

    const auto background = ToColorRef(colors[0]);
    Brush brush(CreateSolidBrush(background), DeleteObject);
    if (!brush) {
        throw std::runtime_error("Could not create the window background brush");
    }
    return {background, ToColorRef(colors[1]), std::move(brush)};
}

void WindowTheme::Select(config::ThemeMode mode) noexcept {
    HIGHCONTRASTW high_contrast{};
    high_contrast.cbSize = sizeof(high_contrast);
    high_contrast_ =
        SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(high_contrast), &high_contrast, 0) &&
        (high_contrast.dwFlags & HCF_HIGHCONTRASTON) != 0;
    use_dark_ = mode == config::ThemeMode::kDark || (mode == config::ThemeMode::kSystem && IsSystemAppThemeDark());
}

void WindowTheme::Apply(HWND window) const noexcept {
    if (window == nullptr) {
        return;
    }
    const auto& palette = GetPalette();
    const BOOL dark = !high_contrast_ && use_dark_;
    const COLORREF background = high_contrast_ ? DWMWA_COLOR_DEFAULT : palette.background;
    const COLORREF text = high_contrast_ ? DWMWA_COLOR_DEFAULT : palette.primary_text;
    DwmSetWindowAttribute(window, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
    DwmSetWindowAttribute(window, DWMWA_CAPTION_COLOR, &background, sizeof(background));
    DwmSetWindowAttribute(window, DWMWA_TEXT_COLOR, &text, sizeof(text));
    RedrawWindow(window, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

HBRUSH WindowTheme::GetBackgroundBrush() const noexcept {
    return high_contrast_ ? GetSysColorBrush(COLOR_WINDOW) : GetPalette().brush.get();
}

bool WindowTheme::UsesHighContrast() const noexcept { return high_contrast_; }

HBRUSH WindowTheme::ColorStaticText(HDC dc) const noexcept {
    const auto& palette = GetPalette();
    SetBkColor(dc, high_contrast_ ? GetSysColor(COLOR_WINDOW) : palette.background);
    SetTextColor(dc, high_contrast_ ? GetSysColor(COLOR_WINDOWTEXT) : palette.primary_text);
    return GetBackgroundBrush();
}

const WindowTheme::Palette& WindowTheme::GetPalette() const noexcept { return use_dark_ ? dark_ : light_; }

}  // namespace glyphbird::win32
