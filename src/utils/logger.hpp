#pragma once

#include <exception>
#include <string_view>

namespace glyphbird::utils {

class Logger {
public:
#ifdef GLYPHBIRD_DEBUG_LOGGING
    [[nodiscard]] static bool OpenDebugConsole(const wchar_t* title) noexcept;
#endif

    // The logging levels intentionally use one-letter names.
    // NOLINTBEGIN(readability-identifier-naming)
#ifdef GLYPHBIRD_DEBUG_LOGGING
    static void d(std::string_view tag, std::string_view message) noexcept;
    static void i(std::string_view tag, std::string_view message) noexcept;
    static void w(std::string_view tag, std::string_view message) noexcept;
    static void w(std::string_view tag, std::string_view context, const std::exception& error) noexcept;
#endif
    static void e(std::string_view tag, std::string_view message) noexcept;
    static void e(std::string_view tag, std::string_view context, const std::exception& error) noexcept;
    // NOLINTEND(readability-identifier-naming)
};

}  // namespace glyphbird::utils
