#include "tray_icon.hpp"

#include <chrono>
#include <iterator>
#include <mutex>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <utility>

#include <windows.h>

#include <shellapi.h>

#include "window_icons.hpp"

namespace glyphbird::win32 {
namespace {

constexpr UINT kTrayIconId = 1;
constexpr auto kHealthInterval = std::chrono::seconds(2);

class TrayRegistration {
public:
    TrayRegistration(HINSTANCE instance, HWND window, UINT callback_message, std::wstring_view tooltip) noexcept;
    ~TrayRegistration();

    TrayRegistration(const TrayRegistration&) = delete;
    TrayRegistration& operator=(const TrayRegistration&) = delete;

    [[nodiscard]] bool Recreate(std::stop_token stop) noexcept;
    [[nodiscard]] bool IsAvailable() const noexcept;
    [[nodiscard]] std::optional<RECT> GetBounds() const noexcept;
    [[nodiscard]] UINT GetDpi() const noexcept;
    void RestoreFocus() noexcept;

private:
    void Remove() noexcept;
    [[nodiscard]] bool IsRegistered() const noexcept;

    HINSTANCE instance_;
    NOTIFYICONDATAW data_{};
    HWND taskbar_ = nullptr;
};

TrayRegistration::TrayRegistration(HINSTANCE instance, HWND window, UINT callback_message, std::wstring_view tooltip)
    noexcept
    : instance_(instance) {
    data_.cbSize = sizeof(data_);
    data_.hWnd = window;
    data_.uID = kTrayIconId;
    data_.uFlags = NIF_MESSAGE | NIF_TIP | NIF_SHOWTIP;
    data_.uCallbackMessage = callback_message;
    const auto size = tooltip.copy(data_.szTip, std::size(data_.szTip) - 1);
    data_.szTip[size] = L'\0';
}

TrayRegistration::~TrayRegistration() { Remove(); }

bool TrayRegistration::Recreate(std::stop_token stop) noexcept {
    Remove();
    if (stop.stop_requested()) {
        return false;
    }
    const auto taskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (taskbar == nullptr) {
        return false;
    }
    const auto taskbar_dpi = GetDpiForWindow(taskbar);
    const auto icon = LoadSmallAppIcon(instance_, taskbar_dpi != 0 ? taskbar_dpi : GetDpiForSystem());
    if (!icon) {
        return false;
    }
    auto registration = data_;
    registration.uFlags |= NIF_ICON;
    registration.hIcon = icon.get();
    if (!Shell_NotifyIconW(NIM_ADD, &registration)) {
        return false;
    }
    taskbar_ = taskbar;
    if (stop.stop_requested()) {
        return false;
    }
    data_.uVersion = NOTIFYICON_VERSION_4;
    if (!Shell_NotifyIconW(NIM_SETVERSION, &data_)) {
        Remove();
    }
    return IsRegistered();
}

void TrayRegistration::Remove() noexcept {
    const auto taskbar = std::exchange(taskbar_, nullptr);
    if (taskbar != nullptr && IsWindow(taskbar)) {
        Shell_NotifyIconW(NIM_DELETE, &data_);
    }
}

bool TrayRegistration::IsRegistered() const noexcept { return taskbar_ != nullptr && IsWindow(taskbar_); }

bool TrayRegistration::IsAvailable() const noexcept {
    if (!IsRegistered()) {
        return false;
    }
    // Check that Explorer still recognizes the icon without changing its properties.
    NOTIFYICONDATAW probe{};
    probe.cbSize = sizeof(probe);
    probe.hWnd = data_.hWnd;
    probe.uID = data_.uID;
    return Shell_NotifyIconW(NIM_MODIFY, &probe) != FALSE;
}

std::optional<RECT> TrayRegistration::GetBounds() const noexcept {
    NOTIFYICONIDENTIFIER identifier{};
    identifier.cbSize = sizeof(identifier);
    identifier.hWnd = data_.hWnd;
    identifier.uID = data_.uID;
    RECT bounds{};
    if (SUCCEEDED(Shell_NotifyIconGetRect(&identifier, &bounds))) {
        return bounds;
    }
    return std::nullopt;
}

UINT TrayRegistration::GetDpi() const noexcept {
    const auto dpi = GetDpiForWindow(taskbar_);
    return dpi != 0 ? dpi : GetDpiForSystem();
}

void TrayRegistration::RestoreFocus() noexcept { Shell_NotifyIconW(NIM_SETFOCUS, &data_); }

}  // namespace

TrayIcon::TrayIcon(
    HINSTANCE instance,
    HWND window,
    UINT callback_message,
    UINT update_message,
    std::wstring_view tooltip
)
    : window_(window),
      update_message_(update_message),
      worker_([this, instance, callback_message, title = std::wstring(tooltip)](std::stop_token stop) {
          Run(stop, instance, callback_message, title);
      }) {}

void TrayIcon::Submit(Request request) {
    {
        const std::lock_guard lock(mutex_);
        requests_ |= static_cast<unsigned>(request);
    }
    wake_.notify_one();
}

void TrayIcon::Stop() noexcept { worker_.request_stop(); }

TrayIcon::MenuPlacement TrayIcon::GetMenuPlacement() {
    const std::lock_guard lock(mutex_);
    return placement_;
}

bool TrayIcon::Matches(LPARAM notification) noexcept { return HIWORD(notification) == kTrayIconId; }

void TrayIcon::Publish(Update update) const noexcept {
    PostMessageW(window_, update_message_, static_cast<WPARAM>(update), 0);
}

void TrayIcon::Run(std::stop_token stop, HINSTANCE instance, UINT callback_message, std::wstring_view tooltip) {
    using Clock = std::chrono::steady_clock;
    {
        TrayRegistration icon(instance, window_, callback_message, tooltip);
        auto refresh_at = Clock::now();
        std::optional<bool> available;
        while (!stop.stop_requested()) {
            std::unique_lock lock(mutex_);
            wake_.wait_until(lock, stop, refresh_at, [this] { return requests_ != 0; });
            const auto requests = std::exchange(requests_, 0U);
            lock.unlock();
            if (stop.stop_requested()) {
                break;
            }

            const bool recreate = (requests & static_cast<unsigned>(Request::kRecreate)) != 0;
            if (recreate || Clock::now() >= refresh_at) {
                const bool ready = (!recreate && icon.IsAvailable()) || (!stop.stop_requested() && icon.Recreate(stop));
                if (available != ready && !stop.stop_requested()) {
                    available = ready;
                    Publish(ready ? Update::kAvailable : Update::kUnavailable);
                }
                refresh_at = Clock::now() + kHealthInterval;
            }
            if (!available.value_or(false) || stop.stop_requested()) {
                continue;
            }
            if ((requests & static_cast<unsigned>(Request::kMenuPlacement)) != 0) {
                const MenuPlacement placement{icon.GetBounds(), icon.GetDpi()};
                {
                    const std::lock_guard placement_lock(mutex_);
                    placement_ = placement;
                }
                Publish(Update::kMenuPlacement);
            }
            if ((requests & static_cast<unsigned>(Request::kRestoreFocus)) != 0 && !stop.stop_requested()) {
                icon.RestoreFocus();
            }
        }
    }
    Publish(Update::kStopped);
}

}  // namespace glyphbird::win32
