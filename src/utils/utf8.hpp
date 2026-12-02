#pragma once

#include <string>
#include <string_view>

namespace glyphbird::utils {

[[nodiscard]] std::wstring Utf8ToWide(std::string_view text);

}  // namespace glyphbird::utils
