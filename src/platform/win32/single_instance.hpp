#pragma once

#include <memory>

#include <windows.h>

namespace glyphbird::win32 {

class SingleInstance {
public:
    SingleInstance(const wchar_t* mutex_name, const wchar_t* window_class, UINT activation_message);
    ~SingleInstance();

    SingleInstance(const SingleInstance&) = delete;
    SingleInstance& operator=(const SingleInstance&) = delete;

    [[nodiscard]] bool IsPrimary() const noexcept;

private:
    std::unique_ptr<void, decltype(&CloseHandle)> mutex_;
    bool is_primary_ = false;
};

}  // namespace glyphbird::win32
