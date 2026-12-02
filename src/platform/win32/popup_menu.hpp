#pragma once

#include <memory>
#include <string>
#include <type_traits>

#include <windows.h>

#include "window_theme.hpp"

namespace glyphbird::win32 {

class PopupMenuStyle {
public:
    PopupMenuStyle(const WindowTheme& theme, UINT dpi) noexcept;

    void Apply(HMENU menu) const noexcept;
    [[nodiscard]] bool IsCustom() const noexcept;
    [[nodiscard]] bool Measure(MEASUREITEMSTRUCT& item, const std::wstring& label) const noexcept;
    [[nodiscard]] bool Draw(const DRAWITEMSTRUCT& item, const std::wstring& label) const noexcept;

private:
    const WindowTheme& theme_;
    std::unique_ptr<std::remove_pointer_t<HFONT>, decltype(&DeleteObject)> font_;
    int horizontal_padding_;
    int vertical_padding_;
};

struct PopupMenuItem {
    PopupMenuItem(const PopupMenuStyle& style, const std::wstring& label) noexcept : style(style), label(label) {}

    const PopupMenuStyle& style;
    const std::wstring& label;
};

[[nodiscard]] bool AppendPopupCommand(HMENU menu, UINT command, const PopupMenuItem& item) noexcept;
[[nodiscard]] bool MeasurePopupCommand(MEASUREITEMSTRUCT& item) noexcept;
[[nodiscard]] bool DrawPopupCommand(const DRAWITEMSTRUCT& item) noexcept;

}  // namespace glyphbird::win32
