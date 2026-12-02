#include "single_instance.hpp"

#include <algorithm>
#include <chrono>
#include <system_error>

#include <windows.h>

namespace glyphbird::win32 {
namespace {

using StartupClock = std::chrono::steady_clock;
constexpr auto kStartupPollInterval = std::chrono::milliseconds(50);
constexpr auto kActivationAttemptTimeout = std::chrono::milliseconds(150);
constexpr auto kStartupTimeout = std::chrono::seconds(3);

DWORD RemainingTimeout(StartupClock::time_point deadline, std::chrono::milliseconds limit) noexcept {
    const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - StartupClock::now());
    return static_cast<DWORD>(std::clamp(remaining, std::chrono::milliseconds::zero(), limit).count());
}

bool RequestActivation(const wchar_t* window_class, UINT activation_message, UINT timeout) noexcept {
    const HWND window = FindWindowW(window_class, nullptr);
    DWORD process_id = 0;
    if (window == nullptr || GetWindowThreadProcessId(window, &process_id) == 0) {
        return false;
    }
    AllowSetForegroundWindow(process_id);
    DWORD_PTR acknowledgement = 0;
    const auto delivered = SendMessageTimeoutW(
        window,
        activation_message,
        0,
        0,
        SMTO_BLOCK | SMTO_ABORTIFHUNG | SMTO_ERRORONEXIT,
        timeout,
        &acknowledgement
    );
    return delivered != 0 && acknowledgement == TRUE;
}

}  // namespace

SingleInstance::SingleInstance(const wchar_t* mutex_name, const wchar_t* window_class, UINT activation_message)
    : mutex_(CreateMutexExW(nullptr, mutex_name, 0, SYNCHRONIZE | MUTEX_MODIFY_STATE), CloseHandle) {
    if (!mutex_) {
        throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "CreateMutexExW");
    }
    const auto deadline = StartupClock::now() + kStartupTimeout;
    do {
        switch (WaitForSingleObject(mutex_.get(), RemainingTimeout(deadline, kStartupPollInterval))) {
            case WAIT_OBJECT_0:
            case WAIT_ABANDONED:
                is_primary_ = true;
                return;
            case WAIT_TIMEOUT: {
                const auto timeout = RemainingTimeout(deadline, kActivationAttemptTimeout);
                if (timeout != 0 && RequestActivation(window_class, activation_message, timeout)) {
                    return;
                }
                break;
            }
            default:
                throw std::system_error(
                    static_cast<int>(GetLastError()),
                    std::system_category(),
                    "WaitForSingleObject"
                );
        }
    } while (StartupClock::now() < deadline);
    throw std::system_error(ERROR_TIMEOUT, std::system_category(), "The existing instance has no available window");
}

SingleInstance::~SingleInstance() {
    if (is_primary_) {
        ReleaseMutex(mutex_.get());
    }
}

bool SingleInstance::IsPrimary() const noexcept { return is_primary_; }

}  // namespace glyphbird::win32
