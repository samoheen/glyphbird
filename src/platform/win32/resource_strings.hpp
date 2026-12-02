#pragma once

#include <string>

#include <windows.h>

namespace glyphbird::win32 {

[[nodiscard]] std::wstring LoadResourceString(HINSTANCE instance, UINT id);

}  // namespace glyphbird::win32
