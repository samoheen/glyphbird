#include "config_viewer.hpp"

#include <string>

#include <windows.h>

#include "config/config.hpp"
#include "resources/resource.h"
#include "utils/logger.hpp"
#include "utils/utf8.hpp"

namespace glyphbird::app {
namespace {

constexpr auto kViewerKey = config::ConfigKey::kConfigViewer;

void ShowConfigValues(HWND dialog, const config::Config& settings) {
    std::string text;
    for (const auto& [name, value] : settings.GetEffectiveEntries()) {
        if (!text.empty()) {
            text += "\r\n";
        }
        text.append(name).append(" = ").append(value);
    }
    if (!SetDlgItemTextW(dialog, IDC_CONFIG_VIEWER_VALUES, utils::Utf8ToWide(text).c_str())) {
        utils::Logger::e("config-viewer", "Could not display config values");
    }
}

INT_PTR CALLBACK ViewerProc(HWND dialog, UINT message, WPARAM w_param, LPARAM l_param) noexcept {
    if (message == WM_INITDIALOG) {
        SetLastError(ERROR_SUCCESS);
        if (SetWindowLongPtrW(dialog, DWLP_USER, l_param) == 0 && GetLastError() != ERROR_SUCCESS) {
            DestroyWindow(dialog);
            return FALSE;
        }
        auto& viewer = *reinterpret_cast<ConfigViewer*>(l_param);
        viewer.window = dialog;
        viewer.icons.Update(dialog, GetDpiForWindow(dialog));
        viewer.theme.Apply(dialog);
        return TRUE;
    }
    if (message == WM_CLOSE || (message == WM_COMMAND && LOWORD(w_param) == IDCANCEL)) {
        DestroyWindow(dialog);
        return TRUE;
    }
    auto* viewer = reinterpret_cast<ConfigViewer*>(GetWindowLongPtrW(dialog, DWLP_USER));
    if (viewer != nullptr) {
        switch (message) {
            case WM_CTLCOLORDLG:
                return reinterpret_cast<INT_PTR>(viewer->theme.GetBackgroundBrush());
            case WM_CTLCOLORSTATIC:
                return reinterpret_cast<INT_PTR>(viewer->theme.ColorStaticText(reinterpret_cast<HDC>(w_param)));
            case WM_DPICHANGED:
                viewer->icons.Update(dialog, HIWORD(w_param));
                break;
            case WM_NCDESTROY:
                viewer->window = nullptr;
                SetWindowLongPtrW(dialog, DWLP_USER, 0);
                break;
            default:
                break;
        }
    }
    return FALSE;
}

}  // namespace

bool IsConfigViewerEnabled(const config::Config& settings) { return settings.IsEnabled(kViewerKey); }

void RefreshConfigViewer(HWND dialog, const config::Config& settings) {
    if (dialog == nullptr) {
        return;
    }
    if (!IsConfigViewerEnabled(settings)) {
        DestroyWindow(dialog);
        return;
    }
    ShowConfigValues(dialog, settings);
}

void ShowConfigViewer(
    HINSTANCE instance,
    HWND owner,
    ConfigViewer& viewer,
    const std::wstring& title,
    const config::Config& settings
) {
    if (!IsConfigViewerEnabled(settings)) {
        return;
    }
    if (viewer.window == nullptr) {
        const auto dialog = CreateDialogParamW(
            instance,
            MAKEINTRESOURCEW(IDD_CONFIG_VIEWER),
            owner,
            ViewerProc,
            reinterpret_cast<LPARAM>(&viewer)
        );
        if (dialog == nullptr || viewer.window == nullptr) {
            utils::Logger::e("config-viewer", "Could not open the config viewer");
            return;
        }
        SetWindowTextW(viewer.window, title.c_str());
        ShowConfigValues(viewer.window, settings);
    }
    ShowWindow(viewer.window, SW_SHOW);
    SetForegroundWindow(viewer.window);
}

}  // namespace glyphbird::app
