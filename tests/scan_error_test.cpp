#include <gtest/gtest.h>

#include <string>
#include <string_view>

#include "scan.hpp"

// Классификатор ссылок и прочих неподдерживаемых типов фиксируется на компиляции,
// а итоговое поведение scan — рантайм-тестом ReferenceTypeGivesError.
static_assert(!stdx::details::is_supported_type_v<int &>);
static_assert(!stdx::details::is_supported_type_v<int &&>);
static_assert(!stdx::details::is_supported_type_v<char>);
static_assert(!stdx::details::is_supported_type_v<bool>);
static_assert(!stdx::details::is_supported_type_v<void *>);
static_assert(stdx::details::is_supported_type_v<int>);
static_assert(stdx::details::is_supported_type_v<const double>);
static_assert(stdx::details::is_supported_type_v<std::string_view>);

namespace {

bool message_contains(const stdx::details::scan_error &err, std::string_view part) {
    return err.message.find(part) != std::string::npos;
}

}  // namespace

// ============================================================
// Ошибки формата — несоответствие числа плейсхолдеров и типов
// ============================================================

// Явная форма {%u} — знаковому типу ошибка несовместимости.
TEST(Scan, UnsignedSpecifierTypeMismatch) {
    auto result = stdx::scan<int>("42", "{%u}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Type mismatch for specifier"));
}

// char не входит в список поддерживаемых типов: сквозной сценарий ошибки.
TEST(Scan, CharTypeIsUnsupported) {
    auto result = stdx::scan<char>("x", "{}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Unsupported type in scan"));
}

TEST(Scan, MorePlaceholdersThanTypes) {
    auto result = stdx::scan<int>("1 2", "{} {}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Placeholder count mismatch"));
    EXPECT_TRUE(message_contains(result.error(), "expected 1"));
    EXPECT_TRUE(message_contains(result.error(), "got 2"));
}

TEST(Scan, FewerPlaceholdersThanTypes) {
    auto result = stdx::scan<int, int>("1", "{}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Placeholder count mismatch"));
    EXPECT_TRUE(message_contains(result.error(), "expected 2"));
    EXPECT_TRUE(message_contains(result.error(), "got 1"));
}

// ============================================================
// Пробрасывание ошибок с нижних уровней (parse_value,
// parse_conversion_specifier) — scan возвращает исходную ошибку
// ============================================================

TEST(Scan, TypeMismatchPropagatesToCaller) {
    auto result = stdx::scan<int>("value", "{%f}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Type mismatch for specifier"));
}

TEST(Scan, UnknownSpecifierPropagatesToCaller) {
    auto result = stdx::scan<int>("1", "{%x}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Unknown conversion specifier"));
}

TEST(Scan, OutOfRangePropagatesToCaller) {
    auto result = stdx::scan<int>("number 99999999999999", "number {}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Value out of range"));
}

TEST(Scan, FloatingOutOfRangePropagatesToCaller) {
    auto result = stdx::scan<double>("value 1e999", "value {}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Value out of range"));
}

TEST(Scan, TrailingCharactersPropagatesToCaller) {
    auto result = stdx::scan<int>("number 12abc", "number {}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Trailing characters after value"));
}

// Плейсхолдер в сообщении об ошибке указывается в исходном виде — с процентом.
TEST(Scan, UnknownSpecifierErrorKeepsPercent) {
    auto result = stdx::scan<int>("42", "{%x}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), R"(Unknown conversion specifier: "%x")"));
}

TEST(Scan, InvalidNumberPropagatesToCaller) {
    auto result = stdx::scan<int>("abc", "{}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Cannot parse value"));
}

// Для числовых типов наличие строки, не входящей в формат, даёт ошибку парсинга.
// Ведущий пробел перед якорем допустим, поэтому
// ошибка именно «Trailing characters», а не якорная.
TEST(Scan, TrailingTextIsParsingError) {
    auto result = stdx::scan<int>(" number 1 hello world", "number {}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Trailing characters after value"));
}
