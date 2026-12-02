#pragma once

#include <memory>
#include <type_traits>

#include <windows.h>

namespace glyphbird::win32 {

using Icon = std::unique_ptr<std::remove_pointer_t<HICON>, decltype(&DestroyIcon)>;

[[nodiscard]] Icon LoadSmallAppIcon(HINSTANCE instance, UINT dpi) noexcept;

class WindowIcons {
public:
    void Update(HWND window, UINT dpi) noexcept;

private:
    Icon small_{nullptr, DestroyIcon};
    Icon large_{nullptr, DestroyIcon};
};

}  // namespace glyphbird::win32
