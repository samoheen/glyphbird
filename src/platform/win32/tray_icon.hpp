#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <stop_token>
#include <string_view>
#include <thread>

#include <windows.h>

namespace glyphbird::win32 {

class TrayIcon {
public:
    enum class Request : unsigned { kRecreate = 1, kMenuPlacement = 2, kRestoreFocus = 4 };
    enum class Update : WPARAM { kAvailable, kUnavailable, kMenuPlacement, kStopped };

    struct MenuPlacement {
        std::optional<RECT> bounds;
        UINT dpi = USER_DEFAULT_SCREEN_DPI;
    };

    TrayIcon(HINSTANCE instance, HWND window, UINT callback_message, UINT update_message, std::wstring_view tooltip);

    TrayIcon(const TrayIcon&) = delete;
    TrayIcon& operator=(const TrayIcon&) = delete;

    void Submit(Request request);
    void Stop() noexcept;
    [[nodiscard]] MenuPlacement GetMenuPlacement();
    [[nodiscard]] static bool Matches(LPARAM notification) noexcept;

private:
    void Run(std::stop_token stop, HINSTANCE instance, UINT callback_message, std::wstring_view tooltip);
    void Publish(Update update) const noexcept;

    HWND window_;
    UINT update_message_;
    std::mutex mutex_;
    std::condition_variable_any wake_;
    unsigned requests_ = 0;
    MenuPlacement placement_{};
    std::jthread worker_;
};

}  // namespace glyphbird::win32
