#include <gtest/gtest.h>

#include <string>
#include <string_view>

#include "parse.hpp"

// type_spec вызывается только с неквалифицированными типами:
// гарантия лежит на build_result, который снимает cv до парсинга.
static_assert(stdx::details::type_spec<int> == 'd');
static_assert(stdx::details::type_spec<unsigned int> == 'u');
static_assert(stdx::details::type_spec<double> == 'f');
static_assert(stdx::details::type_spec<std::string_view> == 's');

using stdx::details::parse_value_with_format;

namespace {

struct Dummy {};

}  // namespace

// ============================================================
// parse_value_with_format — цепочка грамматика -> совместимость -> парсинг
// ============================================================

// Пустой спецификатор "{}" универсален: принимает любой поддерживаемый тип.
TEST(ParseValueWithFormat, EmptySpecifierAcceptsAnySupportedType) {
    auto as_int = parse_value_with_format<int>("42", "");
    ASSERT_TRUE(as_int.has_value());
    EXPECT_EQ(*as_int, 42);

    auto as_double = parse_value_with_format<double>("3.14", "");
    ASSERT_TRUE(as_double.has_value());
    EXPECT_DOUBLE_EQ(*as_double, 3.14);

    auto as_string = parse_value_with_format<std::string>("alice", "");
    ASSERT_TRUE(as_string.has_value());
    EXPECT_EQ(*as_string, "alice");
}

// {%d} со знаковым типом — совместим.
TEST(ParseValueWithFormat, SignedSpecifierWithSignedType) {
    auto result = parse_value_with_format<int>("42", "%d");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 42);
}

// {%u} с беззнаковым типом — совместим.
TEST(ParseValueWithFormat, UnsignedSpecifierWithUnsignedType) {
    auto result = parse_value_with_format<unsigned>("42", "%u");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 42u);
}

// {%u} со знаковым типом — ошибка несовместимости, парсинг не запускается.
TEST(ParseValueWithFormat, UnsignedSpecifierWithSignedTypeIsError) {
    auto result = parse_value_with_format<int>("42", "%u");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Type mismatch for specifier: \"%u\"");
}

// {%d} с беззнаковым — симметричный сценарий несовместимости.
TEST(ParseValueWithFormat, SignedSpecifierWithUnsignedTypeIsError) {
    auto result = parse_value_with_format<unsigned>("42", "%d");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Type mismatch for specifier: \"%d\"");
}

// {%f} с целым — симметричный сценарий несовместимости.
TEST(ParseValueWithFormat, FloatSpecifierWithIntTypeIsError) {
    auto result = parse_value_with_format<int>("3.14", "%f");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Type mismatch for specifier: \"%f\"");
}

// {%f} с плавающим типом — позитивный сценарий спецификатора.
TEST(ParseValueWithFormat, FloatSpecifierWithDoubleType) {
    auto result = parse_value_with_format<double>("3.14", "%f");
    ASSERT_TRUE(result.has_value());
    EXPECT_DOUBLE_EQ(*result, 3.14);
}

// Неизвестный спецификатор отсекается на уровне грамматики.
TEST(ParseValueWithFormat, UnknownSpecifierIsError) {
    auto result = parse_value_with_format<int>("42", "%x");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, R"(Unknown conversion specifier: "%x")");
}

// Ошибка самого парсинга пробрасывается наружу без искажения.
TEST(ParseValueWithFormat, ParsingErrorPropagates) {
    auto result = parse_value_with_format<int>("abc", "");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"abc\"");
}

TEST(ParseValueWithFormat, StringSpecifierWithStringView) {
    auto result = parse_value_with_format<std::string_view>("alice", "%s");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "alice");
}

TEST(ParseValueWithFormat, IntSpecifierWithStringViewIsError) {
    // Числовые спецификаторы не принимают строковые типы — в обе стороны.
    auto result = parse_value_with_format<std::string_view>("42", "%d");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Type mismatch for specifier: \"%d\"");
}

// Неподдержанный тип отсекается первой проверкой parse_value_with_format.
TEST(ParseValueWithFormat, UnsupportedTypeIsError) {
    auto result = parse_value_with_format<Dummy>("x", "");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unsupported type for parse_value_with_format");
}
