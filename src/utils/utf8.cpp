#include "utf8.hpp"

#include <climits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

#include <windows.h>

namespace glyphbird::utils {

std::wstring Utf8ToWide(std::string_view text) {
    if (text.empty()) {
        return {};
    }
    if (text.size() > INT_MAX) {
        throw std::length_error("UTF-8 text exceeds the Win32 conversion limit");
    }
    const auto bytes = static_cast<int>(text.size());
    const auto length = MultiByteToWideChar(CP_UTF8, 0, text.data(), bytes, nullptr, 0);
    if (length == 0) {
        throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "MultiByteToWideChar");
    }
    std::wstring result(length, L'\0');
    if (MultiByteToWideChar(CP_UTF8, 0, text.data(), bytes, result.data(), length) == 0) {
        throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "MultiByteToWideChar");
    }
    return result;
}

}  // namespace glyphbird::utils
