#include <stdexcept>

#include <gtest/gtest.h>

#include "utils/ini_reader.hpp"

namespace glyphbird::utils {
namespace {

TEST(IniReaderTest, ReadsUtf8BomAndKeepsSourceLineNumbers) {
    const auto entries = ParseIni("\xEF\xBB\xBF# comment\r\n\t theme = dark \r\n\r\n; another comment\r\nflag=true");

    ASSERT_EQ(entries.size(), 2U);
    EXPECT_EQ(entries[0].key, "theme");
    EXPECT_EQ(entries[0].value, "dark");
    EXPECT_EQ(entries[0].line_number, 2U);
    EXPECT_EQ(entries[1].key, "flag");
    EXPECT_EQ(entries[1].value, "true");
    EXPECT_EQ(entries[1].line_number, 5U);
}

TEST(IniReaderTest, PreservesEmptyValuesAndExtraEquals) {
    const auto entries = ParseIni("empty=\nvalue=a=b\n");

    ASSERT_EQ(entries.size(), 2U);
    EXPECT_TRUE(entries[0].value.empty());
    EXPECT_EQ(entries[1].value, "a=b");
}

TEST(IniReaderTest, AcceptsAnEmptyDocument) { EXPECT_TRUE(ParseIni("").empty()); }

TEST(IniReaderTest, RejectsMissingSeparators) {
    EXPECT_THROW(static_cast<void>(ParseIni("theme=dark\nbroken\n")), std::runtime_error);
}

TEST(IniReaderTest, RejectsEmptyKeys) { EXPECT_THROW(static_cast<void>(ParseIni(" =dark\n")), std::runtime_error); }

}  // namespace
}  // namespace glyphbird::utils
