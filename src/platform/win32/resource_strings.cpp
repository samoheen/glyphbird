#include "resource_strings.hpp"

#include <format>
#include <stdexcept>
#include <string>

#include <windows.h>

namespace glyphbird::win32 {

std::wstring LoadResourceString(HINSTANCE instance, UINT id) {
    const wchar_t* text = nullptr;
    // A zero buffer size returns a pointer to the resource and its length.
    const int length = LoadStringW(instance, id, reinterpret_cast<LPWSTR>(&text), 0);
    if (length == 0) {
        throw std::runtime_error(std::format("Missing string resource {}", id));
    }
    return std::wstring(text, static_cast<std::wstring::size_type>(length));
}

}  // namespace glyphbird::win32
