#include "main_window.hpp"

#include <atomic>
#include <cstdlib>
#include <exception>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>

#include <windows.h>

#include <shellapi.h>

#include "config/config.hpp"
#include "config_viewer.hpp"
#include "platform/win32/popup_menu.hpp"
#include "platform/win32/resource_strings.hpp"
#include "platform/win32/tray_icon.hpp"
#include "platform/win32/window_icons.hpp"
#include "platform/win32/window_theme.hpp"
#include "resources/resource.h"
#include "utils/logger.hpp"

namespace glyphbird::app {
namespace {

constexpr UINT kTrayNotification = WM_APP + 1;
constexpr UINT kTrayUpdate = WM_APP + 3;
constexpr WORD kMenuCommandSource = 0;
constexpr WORD kAcceleratorCommandSource = 1;

enum class TrayCommand : UINT { kOpen = 1, kConfigViewer = 2, kExit = 3 };

struct WindowState {
    WindowState(HINSTANCE instance, const config::Config& settings, std::function<void()> reload_config)
        : instance(instance),
          settings(settings),
          reload_config(std::move(reload_config)),
          open_label(win32::LoadResourceString(instance, IDS_TRAY_OPEN)),
          viewer_label(win32::LoadResourceString(instance, IDS_CONFIG_VIEWER)),
          exit_label(win32::LoadResourceString(instance, IDS_TRAY_EXIT)),
          taskbar_created(RegisterWindowMessageW(L"TaskbarCreated")),
          theme(instance),
          viewer{theme} {}

    HINSTANCE instance;
    const config::Config& settings;
    std::function<void()> reload_config;
    std::wstring open_label;
    std::wstring viewer_label;
    std::wstring exit_label;
    UINT taskbar_created;
    std::optional<win32::TrayIcon> tray;
    win32::WindowIcons icons;
    win32::WindowTheme theme;
    ConfigViewer viewer;
    bool tray_available = false;
    bool is_running = false;
    int exit_code = EXIT_SUCCESS;
};

#ifdef GLYPHBIRD_DEBUG_LOGGING
constexpr UINT kCloseDebugConsole = WM_APP + 4;
constexpr wchar_t kDebugConsoleTitle[] = L"Glyphbird Debug";
std::atomic<HWND> debug_console_window{nullptr};

BOOL WINAPI HandleDebugConsoleControl(DWORD event) noexcept {
    if (event != CTRL_CLOSE_EVENT) {
        return FALSE;
    }
    const HWND window = debug_console_window.load();
    if (window != nullptr) {
        const auto gui_thread = GetWindowThreadProcessId(window, nullptr);
        const std::unique_ptr<void, decltype(&CloseHandle)>
            thread(OpenThread(SYNCHRONIZE, FALSE, gui_thread), CloseHandle);
        if (PostMessageW(window, kCloseDebugConsole, 0, 0) && thread) {
            // The console host terminates the process once this handler returns.
            WaitForSingleObject(thread.get(), INFINITE);
        }
    }
    return TRUE;
}
#endif

void UpdateWindowTheme(HWND window, WindowState& state) noexcept {
    state.theme.Select(state.settings.GetThemeMode());
    state.theme.Apply(window);
    state.theme.Apply(state.viewer.window);
}

void ShowMainWindow(HWND window) noexcept {
    ShowWindow(window, IsIconic(window) ? SW_RESTORE : SW_SHOW);
    SetForegroundWindow(window);
}

void ExitMainWindow(HWND window, WindowState& state) noexcept {
    if (!state.is_running) {
        return;
    }
    state.is_running = false;
    EndMenu();
    if (state.tray) {
        ShowWindow(window, SW_HIDE);
        state.tray->Stop();
    } else {
        DestroyWindow(window);
    }
}

void ShowTrayMenu(HWND window, WindowState& state, const win32::TrayIcon::MenuPlacement& placement) {
    POINT anchor{};
    const bool has_cursor = GetCursorPos(&anchor);
    UINT alignment = TPM_TOPALIGN;
    // The shell sends the same notification for both input methods.
    if (const auto& bounds = placement.bounds; bounds && (!has_cursor || !PtInRect(&*bounds, anchor))) {
        anchor = {bounds->left, bounds->top};
        alignment = TPM_BOTTOMALIGN;
    } else if (!has_cursor) {
        return;
    }
    const win32::PopupMenuStyle style(state.theme, placement.dpi);
    const win32::PopupMenuItem open_item{style, state.open_label};
    const win32::PopupMenuItem viewer_item{style, state.viewer_label};
    const win32::PopupMenuItem exit_item{style, state.exit_label};
    const std::unique_ptr<std::remove_pointer_t<HMENU>, decltype(&DestroyMenu)> menu(CreatePopupMenu(), DestroyMenu);
    if (!menu || !win32::AppendPopupCommand(menu.get(), static_cast<UINT>(TrayCommand::kOpen), open_item)) {
        return;
    }
    if (IsConfigViewerEnabled(state.settings) &&
        !win32::AppendPopupCommand(menu.get(), static_cast<UINT>(TrayCommand::kConfigViewer), viewer_item))
    {
        return;
    }
    if (!AppendMenuW(menu.get(), MF_SEPARATOR, 0, nullptr) ||
        !win32::AppendPopupCommand(menu.get(), static_cast<UINT>(TrayCommand::kExit), exit_item))
    {
        return;
    }
    style.Apply(menu.get());

    SetForegroundWindow(window);
    const auto command = TrackPopupMenu(
        menu.get(),
        alignment | TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY,
        anchor.x,
        anchor.y,
        0,
        window,
        nullptr
    );
    if (!state.is_running) {
        return;
    }
    PostMessageW(window, WM_NULL, 0, 0);
    if (command == static_cast<UINT>(TrayCommand::kExit)) {
        ExitMainWindow(window, state);
    } else if (command != 0) {
        PostMessageW(window, WM_COMMAND, static_cast<WPARAM>(command), 0);
    } else if (state.tray) {
        state.tray->Submit(win32::TrayIcon::Request::kRestoreFocus);
    }
}

void HandleTrayUpdate(HWND window, WindowState& state, win32::TrayIcon::Update update) {
    if (update == win32::TrayIcon::Update::kStopped) {
        DestroyWindow(window);
        return;
    }
    if (!state.is_running) {
        return;
    }
    switch (update) {
        case win32::TrayIcon::Update::kAvailable:
            state.tray_available = true;
            break;
        case win32::TrayIcon::Update::kUnavailable:
            state.tray_available = false;
#ifdef GLYPHBIRD_DEBUG_LOGGING
            utils::Logger::w("tray", "The tray icon is unavailable");
#endif
            if (!IsWindowVisible(window)) {
                ShowWindow(window, SW_SHOWNOACTIVATE);
            }
            break;
        case win32::TrayIcon::Update::kMenuPlacement:
            if (state.tray_available && state.tray) {
                const auto placement = state.tray->GetMenuPlacement();
                ShowTrayMenu(window, state, placement);
            }
            break;
        case win32::TrayIcon::Update::kStopped:
            break;
    }
}

void HandleTrayCommand(HWND window, WindowState& state, TrayCommand command) {
    switch (command) {
        case TrayCommand::kOpen:
            ShowMainWindow(window);
            break;
        case TrayCommand::kConfigViewer:
            ShowConfigViewer(state.instance, window, state.viewer, state.viewer_label, state.settings);
            break;
        case TrayCommand::kExit:
            ExitMainWindow(window, state);
            break;
    }
}

LRESULT HandleWindowMessage(HWND window, UINT message, WPARAM w_param, LPARAM l_param, WindowState& state) {
    if (state.taskbar_created != 0 && message == state.taskbar_created) {
        if (state.is_running && state.tray) {
            state.tray->Submit(win32::TrayIcon::Request::kRecreate);
        }
        return 0;
    }
    switch (message) {
        case kActivateMainWindow:
            if (!state.is_running) {
                return FALSE;
            }
            ShowMainWindow(window);
            return state.is_running && IsWindowVisible(window) && !IsIconic(window);
        case kTrayUpdate:
            HandleTrayUpdate(window, state, static_cast<win32::TrayIcon::Update>(w_param));
            return 0;
#ifdef GLYPHBIRD_DEBUG_LOGGING
        case kCloseDebugConsole:
            ExitMainWindow(window, state);
            return 0;
#endif
        case kTrayNotification:
            if (state.is_running && state.tray_available && state.tray && win32::TrayIcon::Matches(l_param)) {
                const auto notification = LOWORD(l_param);
                if (notification == WM_CONTEXTMENU) {
                    state.tray->Submit(win32::TrayIcon::Request::kMenuPlacement);
                } else if (
                    notification == NIN_SELECT || notification == NIN_KEYSELECT || notification == WM_LBUTTONDBLCLK
                )
                {
                    ShowMainWindow(window);
                }
            }
            return 0;
        case WM_COMMAND:
            if (l_param == 0 && HIWORD(w_param) == kMenuCommandSource) {
                HandleTrayCommand(window, state, static_cast<TrayCommand>(LOWORD(w_param)));
                return 0;
            }
            if (l_param == 0 && HIWORD(w_param) == kAcceleratorCommandSource && LOWORD(w_param) == IDM_RELOAD_CONFIG) {
                if (state.reload_config) {
                    state.reload_config();
                    UpdateWindowTheme(window, state);
                    RefreshConfigViewer(state.viewer.window, state.settings);
                }
                return 0;
            }
            break;
        case WM_SETTINGCHANGE:
        case WM_SYSCOLORCHANGE:
        case WM_THEMECHANGED:
            UpdateWindowTheme(window, state);
            break;
        case WM_MEASUREITEM:
            if (w_param == 0 && l_param != 0 &&
                win32::MeasurePopupCommand(*reinterpret_cast<MEASUREITEMSTRUCT*>(l_param)))
            {
                return TRUE;
            }
            break;
        case WM_DRAWITEM:
            if (w_param == 0 && l_param != 0 &&
                win32::DrawPopupCommand(*reinterpret_cast<const DRAWITEMSTRUCT*>(l_param)))
            {
                return TRUE;
            }
            break;
        case WM_ERASEBKGND: {
            RECT client{};
            if (GetClientRect(window, &client)) {
                return FillRect(reinterpret_cast<HDC>(w_param), &client, state.theme.GetBackgroundBrush());
            }
            break;
        }
        case WM_CLOSE:
            if (state.tray_available) {
                ShowWindow(window, SW_HIDE);
            } else {
                ExitMainWindow(window, state);
            }
            return 0;
        case WM_DPICHANGED: {
            state.icons.Update(window, HIWORD(w_param));
            const auto& bounds = *reinterpret_cast<const RECT*>(l_param);
            SetWindowPos(
                window,
                nullptr,
                bounds.left,
                bounds.top,
                bounds.right - bounds.left,
                bounds.bottom - bounds.top,
                SWP_NOACTIVATE | SWP_NOZORDER
            );
            return 0;
        }
        case WM_DESTROY:
            state.is_running = false;
#ifdef GLYPHBIRD_DEBUG_LOGGING
            debug_console_window.store(nullptr);
#endif
            if (state.tray) {
                state.tray->Stop();
            }
            PostQuitMessage(state.exit_code);
            return 0;
        case WM_NCDESTROY:
            SetWindowLongPtrW(window, GWLP_USERDATA, 0);
            break;
        default:
            break;
    }
    return DefWindowProcW(window, message, w_param, l_param);
}

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM w_param, LPARAM l_param) noexcept {
    if (message == WM_NCCREATE) {
        const auto* creation = reinterpret_cast<const CREATESTRUCTW*>(l_param);
        SetLastError(ERROR_SUCCESS);
        const auto
            previous = SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(creation->lpCreateParams));
        if (previous == 0 && GetLastError() != ERROR_SUCCESS) {
            return FALSE;
        }
    }
    auto* state = reinterpret_cast<WindowState*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (state != nullptr) {
        try {
            return HandleWindowMessage(window, message, w_param, l_param, *state);
        } catch (...) {
            state->exit_code = EXIT_FAILURE;
            utils::Logger::e("window", "A window action failed unexpectedly");
            ExitMainWindow(window, *state);
            return 0;
        }
    }
    return DefWindowProcW(window, message, w_param, l_param);
}

}  // namespace

int RunMainWindow(
    HINSTANCE instance,
    int show_command,
    const config::Config& settings,
    std::function<void()> reload_config
) {
    const auto window_title = win32::LoadResourceString(instance, IDS_WINDOW_TITLE);
    const auto icon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_GLYPHBIRD));
    if (icon == nullptr) {
        utils::Logger::e("window", "Could not load the application icon");
        return EXIT_FAILURE;
    }
    const auto accelerators = LoadAcceleratorsW(instance, MAKEINTRESOURCEW(IDA_MAIN_WINDOW));
    if (accelerators == nullptr) {
        utils::Logger::e("window", "Could not load the keyboard shortcuts");
        return EXIT_FAILURE;
    }
    WindowState state(instance, settings, std::move(reload_config));

    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = WindowProc;
    window_class.hInstance = instance;
    window_class.hIcon = icon;
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.lpszClassName = kMainWindowClassName;
    if (RegisterClassExW(&window_class) == 0) {
        return EXIT_FAILURE;
    }

    const HWND window = CreateWindowExW(
        0,
        kMainWindowClassName,
        window_title.c_str(),
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        nullptr,
        nullptr,
        instance,
        &state
    );
    if (window == nullptr) {
        return EXIT_FAILURE;
    }
    state.icons.Update(window, GetDpiForWindow(window));
#ifdef GLYPHBIRD_DEBUG_LOGGING
    if (utils::Logger::OpenDebugConsole(kDebugConsoleTitle)) {
        debug_console_window.store(window);
        if (!SetConsoleCtrlHandler(HandleDebugConsoleControl, TRUE)) {
            debug_console_window.store(nullptr);
            FreeConsole();
            utils::Logger::e("console", "Could not install the debug console close handler");
        }
    }
#endif
    try {
        if (state.reload_config) {
            state.reload_config();
        }
    } catch (...) {
        DestroyWindow(window);
        throw;
    }
    UpdateWindowTheme(window, state);
    try {
        state.tray.emplace(instance, window, kTrayNotification, kTrayUpdate, window_title);
    } catch (const std::exception& error) {
        utils::Logger::e("tray", "Could not start the tray worker", error);
    }

    state.is_running = true;
    ShowWindow(window, show_command);
    if (!state.tray && !IsWindowVisible(window)) {
        ShowWindow(window, SW_SHOW);
    }

    MSG message{};
    for (;;) {
        const int result = GetMessageW(&message, nullptr, 0, 0);
        if (result <= 0) {
            // No window messages are dispatched after this cleanup begins.
            state.is_running = false;
            state.tray.reset();
            if (GetWindowLongPtrW(window, GWLP_USERDATA) == reinterpret_cast<LONG_PTR>(&state)) {
                DestroyWindow(window);
            }
            return result < 0 ? EXIT_FAILURE : static_cast<int>(message.wParam);
        }
        if (!TranslateAcceleratorW(window, accelerators, &message) &&
            (state.viewer.window == nullptr || !IsDialogMessageW(state.viewer.window, &message)))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
}

}  // namespace glyphbird::app
