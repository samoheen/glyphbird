#include "logger.hpp"

#include <exception>
#include <format>
#include <mutex>
#include <string>
#include <string_view>

#include <windows.h>

#include "utf8.hpp"

namespace glyphbird::utils {
namespace {

constexpr WORD kDefaultColor = 0;
constexpr WORD kForegroundMask = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;

struct LogLevel {
    std::string_view label{};
    WORD color = kDefaultColor;
};

#ifdef GLYPHBIRD_DEBUG_LOGGING
constexpr LogLevel kDebug{"DEBUG", kDefaultColor};
constexpr LogLevel kInfo{"INFO", FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY};
constexpr LogLevel kWarning{"WARN", FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY};
#endif
constexpr LogLevel kError{"ERROR", FOREGROUND_RED | FOREGROUND_INTENSITY};
constexpr std::string_view kDefaultTag = "app";

class ParentConsole {
public:
    ParentConsole() noexcept
        : input_(GetStdHandle(STD_INPUT_HANDLE)),
          output_(GetStdHandle(STD_OUTPUT_HANDLE)),
          error_(GetStdHandle(STD_ERROR_HANDLE)),
          attached_(AttachConsole(ATTACH_PARENT_PROCESS) != FALSE) {}

    ~ParentConsole() {
        if (attached_) {
            FreeConsole();
            SetStdHandle(STD_INPUT_HANDLE, input_);
            SetStdHandle(STD_OUTPUT_HANDLE, output_);
            SetStdHandle(STD_ERROR_HANDLE, error_);
        }
    }

    ParentConsole(const ParentConsole&) = delete;
    ParentConsole& operator=(const ParentConsole&) = delete;

    [[nodiscard]] bool IsAttached() const noexcept { return attached_; }

private:
    HANDLE input_;
    HANDLE output_;
    HANDLE error_;
    bool attached_;
};

bool HasOutputHandle(HANDLE output) noexcept {
    return output != nullptr && output != INVALID_HANDLE_VALUE && GetFileType(output) != FILE_TYPE_UNKNOWN;
}

void WriteToHandle(HANDLE output, std::string_view line, WORD color) {
    DWORD mode = 0;
    DWORD written = 0;
    if (!GetConsoleMode(output, &mode)) {
        WriteFile(output, line.data(), static_cast<DWORD>(line.size()), &written, nullptr);
        return;
    }
    const auto wide_line = Utf8ToWide(line);
    CONSOLE_SCREEN_BUFFER_INFO info{};
    const bool changed =
        color != kDefaultColor && GetConsoleScreenBufferInfo(output, &info) &&
        SetConsoleTextAttribute(output, static_cast<WORD>((info.wAttributes & ~kForegroundMask) | color));
    WriteConsoleW(output, wide_line.data(), static_cast<DWORD>(wide_line.size()), &written, nullptr);
    if (changed) {
        SetConsoleTextAttribute(output, info.wAttributes);
    }
}

void WriteToConsole(std::string_view line, WORD color) {
    const HANDLE error = GetStdHandle(STD_ERROR_HANDLE);
    if (HasOutputHandle(error)) {
        WriteToHandle(error, line, color);
        return;
    }

    // Keep the GUI process independent of the terminal after the write.
    const ParentConsole console;
    if (console.IsAttached()) {
        WriteToHandle(GetStdHandle(STD_ERROR_HANDLE), line, color);
    }
}

std::string FormatConsoleLine(std::string_view message, std::string_view tag, const LogLevel& level) {
    SYSTEMTIME time{};
    GetLocalTime(&time);
    return std::format(
        "{:04}-{:02}-{:02} {:02}:{:02}:{:02}.{:03} [{}] [{}]: {}\r\n",
        time.wYear,
        time.wMonth,
        time.wDay,
        time.wHour,
        time.wMinute,
        time.wSecond,
        time.wMilliseconds,
        level.label,
        tag.empty() ? kDefaultTag : tag,
        message
    );
}

void WriteLine(std::string_view tag, std::string_view message, const LogLevel& level, const char* detail = nullptr)
    noexcept {
    try {
        std::string body(message);
        if (detail != nullptr) {
            body += ": ";
            body += detail;
        }
        const auto debug_line =
            tag.empty() ? std::format("[Glyphbird] {}\n", body) : std::format("[Glyphbird/{}] {}\n", tag, body);
        static std::mutex output_mutex;
        const std::lock_guard lock(output_mutex);
        OutputDebugStringA(debug_line.c_str());
        WriteToConsole(FormatConsoleLine(body, tag, level), level.color);
    } catch (...) {
        OutputDebugStringA("[Glyphbird] Could not format a diagnostic message\n");
    }
}

}  // namespace

#ifdef GLYPHBIRD_DEBUG_LOGGING
bool Logger::OpenDebugConsole(const wchar_t* title) noexcept {
    if (GetConsoleCP() != 0 || HasOutputHandle(GetStdHandle(STD_ERROR_HANDLE))) {
        return false;
    }
    const ParentConsole parent;
    if (parent.IsAttached() || !AllocConsole()) {
        return false;
    }
    SetConsoleTitleW(title);
    return true;
}

void Logger::d(std::string_view tag, std::string_view message) noexcept { WriteLine(tag, message, kDebug); }

void Logger::i(std::string_view tag, std::string_view message) noexcept { WriteLine(tag, message, kInfo); }

void Logger::w(std::string_view tag, std::string_view message) noexcept { WriteLine(tag, message, kWarning); }

void Logger::w(std::string_view tag, std::string_view context, const std::exception& error) noexcept {
    WriteLine(tag, context, kWarning, error.what());
}
#endif

void Logger::e(std::string_view tag, std::string_view message) noexcept { WriteLine(tag, message, kError); }

void Logger::e(std::string_view tag, std::string_view context, const std::exception& error) noexcept {
    WriteLine(tag, context, kError, error.what());
}

}  // namespace glyphbird::utils
