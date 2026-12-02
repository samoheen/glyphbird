#pragma once

#include <memory>
#include <type_traits>

#include <windows.h>

#include "config/config.hpp"

namespace glyphbird::win32 {

class WindowTheme {
public:
    explicit WindowTheme(HINSTANCE instance);

    void Select(config::ThemeMode mode) noexcept;
    void Apply(HWND window) const noexcept;
    [[nodiscard]] bool UsesHighContrast() const noexcept;
    [[nodiscard]] HBRUSH GetBackgroundBrush() const noexcept;
    [[nodiscard]] HBRUSH ColorStaticText(HDC dc) const noexcept;

private:
    using Brush = std::unique_ptr<std::remove_pointer_t<HBRUSH>, decltype(&DeleteObject)>;

    struct Palette {
        COLORREF background{};
        COLORREF primary_text{};
        Brush brush{nullptr, DeleteObject};
    };

    [[nodiscard]] static Palette LoadPalette(HINSTANCE instance, WORD resource_id);
    [[nodiscard]] const Palette& GetPalette() const noexcept;

    Palette light_;
    Palette dark_;
    bool use_dark_ = false;
    bool high_contrast_ = false;
};

}  // namespace glyphbird::win32
