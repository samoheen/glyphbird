#include "popup_menu.hpp"

#include <string>

#include <windows.h>

namespace glyphbird::win32 {
namespace {

HFONT CreateMenuFont(UINT dpi) noexcept {
    NONCLIENTMETRICSW metrics{};
    metrics.cbSize = sizeof(metrics);
    if (!SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0, dpi)) {
        return nullptr;
    }
    return CreateFontIndirectW(&metrics.lfMenuFont);
}

}  // namespace

PopupMenuStyle::PopupMenuStyle(const WindowTheme& theme, UINT dpi) noexcept
    : theme_(theme),
      font_(theme.UsesHighContrast() ? nullptr : CreateMenuFont(dpi), DeleteObject),
      horizontal_padding_(MulDiv(12, static_cast<int>(dpi), USER_DEFAULT_SCREEN_DPI)),
      vertical_padding_(MulDiv(5, static_cast<int>(dpi), USER_DEFAULT_SCREEN_DPI)) {}

bool PopupMenuStyle::IsCustom() const noexcept { return font_ && !theme_.UsesHighContrast(); }

void PopupMenuStyle::Apply(HMENU menu) const noexcept {
    if (IsCustom()) {
        MENUINFO info{};
        info.cbSize = sizeof(info);
        info.fMask = MIM_BACKGROUND;
        info.hbrBack = theme_.GetBackgroundBrush();
        SetMenuInfo(menu, &info);
    }
}

bool PopupMenuStyle::Measure(MEASUREITEMSTRUCT& item, const std::wstring& label) const noexcept {
    const HDC dc = GetDC(nullptr);
    if (dc == nullptr) {
        return false;
    }
    const auto previous_font = SelectObject(dc, font_.get());
    SIZE size{};
    const bool measured = GetTextExtentPoint32W(dc, label.c_str(), static_cast<int>(label.size()), &size) != FALSE;
    SelectObject(dc, previous_font);
    ReleaseDC(nullptr, dc);
    if (measured) {
        item.itemWidth = size.cx + 2 * horizontal_padding_;
        item.itemHeight = size.cy + 2 * vertical_padding_;
    }
    return measured;
}

bool PopupMenuStyle::Draw(const DRAWITEMSTRUCT& item, const std::wstring& label) const noexcept {
    const int saved_dc = SaveDC(item.hDC);
    if (saved_dc == 0) {
        return false;
    }
    auto brush = theme_.ColorStaticText(item.hDC);
    if ((item.itemState & ODS_SELECTED) != 0) {
        brush = GetSysColorBrush(COLOR_HIGHLIGHT);
        SetTextColor(item.hDC, GetSysColor(COLOR_HIGHLIGHTTEXT));
    }
    FillRect(item.hDC, &item.rcItem, brush);
    SelectObject(item.hDC, font_.get());
    SetBkMode(item.hDC, TRANSPARENT);
    auto text_bounds = item.rcItem;
    text_bounds.left += horizontal_padding_;
    text_bounds.right -= horizontal_padding_;
    const UINT prefix = (item.itemState & ODS_NOACCEL) != 0 ? DT_HIDEPREFIX : 0;
    DrawTextW(item.hDC, label.c_str(), -1, &text_bounds, DT_VCENTER | DT_SINGLELINE | prefix);
    RestoreDC(item.hDC, saved_dc);
    return true;
}

bool AppendPopupCommand(HMENU menu, UINT command, const PopupMenuItem& item) noexcept {
    if (!AppendMenuW(menu, MF_STRING, command, item.label.c_str())) {
        return false;
    }
    if (!item.style.IsCustom()) {
        return true;
    }
    MENUITEMINFOW info{};
    info.cbSize = sizeof(info);
    info.fMask = MIIM_FTYPE | MIIM_DATA;
    info.fType = MFT_OWNERDRAW;
    info.dwItemData = reinterpret_cast<ULONG_PTR>(&item);
    return SetMenuItemInfoW(menu, command, FALSE, &info) != FALSE;
}

bool MeasurePopupCommand(MEASUREITEMSTRUCT& item) noexcept {
    const auto* command = reinterpret_cast<const PopupMenuItem*>(item.itemData);
    return item.CtlType == ODT_MENU && command != nullptr && command->style.Measure(item, command->label);
}

bool DrawPopupCommand(const DRAWITEMSTRUCT& item) noexcept {
    const auto* command = reinterpret_cast<const PopupMenuItem*>(item.itemData);
    return item.CtlType == ODT_MENU && command != nullptr && command->style.Draw(item, command->label);
}

}  // namespace glyphbird::win32
