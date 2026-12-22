#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <string_view>

#include "parse.hpp"

// type_spec вызывается только с неквалифицированными типами:
// гарантия лежит на build_result, который снимает cv до парсинга.
static_assert(stdx::details::type_spec<int> == 'd');
static_assert(stdx::details::type_spec<unsigned int> == 'u');
static_assert(stdx::details::type_spec<double> == 'f');
static_assert(stdx::details::type_spec<std::string_view> == 's');

using stdx::details::parse_value;
using stdx::details::parse_value_with_format;

// ============================================================
// std::string — единственная ветка без сценария ошибки
// ============================================================

TEST(ParseValue, StringSimple) {
    auto result = parse_value<std::string>("alice");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "alice");
}

TEST(ParseValue, StringTrimsEdgeSpaces) {
    auto result = parse_value<std::string>("  bob ");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "bob");
}

TEST(ParseValue, StringKeepsInnerSpaces) {
    auto result = parse_value<std::string>(" hello world  ");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "hello world");
}

TEST(ParseValue, StringEmptyIsOk) {
    auto result = parse_value<std::string>("");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "");
}

TEST(ParseValue, StringOnlySpacesBecomesEmpty) {
    auto result = parse_value<std::string>("   ");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "");
}

TEST(ParseValue, StringViewSimple) {
    auto result = parse_value<std::string_view>("  bob ");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "bob");
}

// ============================================================
// char — не входит в список поддерживаемых типов задания
// ============================================================

TEST(ParseValue, CharIsUnsupported) {
    // char не входит в список типов задания: строки, целые и плавающие — без char.
    auto result = parse_value<char>("B");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unsupported type for parse_value");
}

// ============================================================
// int — happy path и сценарии ошибок from_chars
// ============================================================

TEST(ParseValue, IntPositive) {
    auto result = parse_value<int>("42");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 42);
}

TEST(ParseValue, IntNegative) {
    auto result = parse_value<int>("-15");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, -15);
}

TEST(ParseValue, IntZero) {
    auto result = parse_value<int>("0");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 0);
}

TEST(ParseValue, IntTrimsSpaces) {
    auto result = parse_value<int>("  7  ");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 7);
}

TEST(ParseValue, IntOutOfRange) {
    auto result = parse_value<int>("99999999999999");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"99999999999999\"");
}

TEST(ParseValue, IntNotANumber) {
    auto result = parse_value<int>("hello");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"hello\"");
}

TEST(ParseValue, IntEmptyIsError) {
    auto result = parse_value<int>("");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"\"");
}

TEST(ParseValue, IntOnlySpacesIsError) {
    auto result = parse_value<int>("   ");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"\"");
}

TEST(ParseValue, IntTrailingCharacters) {
    auto result = parse_value<int>("12abc");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Trailing characters after value: \"12abc\"");
}

// ============================================================
// unsigned — минус отклоняется, переполнение ловится
// ============================================================

TEST(ParseValue, UnsignedSimple) {
    auto result = parse_value<unsigned>("100");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 100u);
}

TEST(ParseValue, UnsignedOutOfRange) {
    auto result = parse_value<unsigned>("99999999999");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"99999999999\"");
}

TEST(ParseValue, UnsignedMinusIsError) {
    auto result = parse_value<unsigned>("-5");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"-5\"");
}

// ============================================================
// long long — широкий тип и его переполнение
// ============================================================

TEST(ParseValue, LongLongMaxValue) {
    auto result = parse_value<long long>("9223372036854775807");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 9223372036854775807LL);
}

TEST(ParseValue, LongLongOutOfRange) {
    auto result = parse_value<long long>("99999999999999999999999");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"99999999999999999999999\"");
}

// ============================================================
// int8_t — это signed char, но НЕ plain char: числовая ветка
// ============================================================

TEST(ParseValue, Int8Simple) {
    auto result = parse_value<int8_t>("100");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 100);
}

TEST(ParseValue, Int8MaxValue) {
    auto result = parse_value<int8_t>("127");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 127);
}

TEST(ParseValue, Int8MinNegative) {
    auto result = parse_value<int8_t>("-128");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, -128);
}

TEST(ParseValue, Int8OutOfRange) {
    auto result = parse_value<int8_t>("200");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"200\"");
}

// ============================================================
// uint8_t — это unsigned char: тоже числовая ветка, НЕ plain char
// ============================================================

TEST(ParseValue, Uint8Simple) {
    auto result = parse_value<uint8_t>("42");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 42);
}

TEST(ParseValue, Uint8Zero) {
    auto result = parse_value<uint8_t>("0");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 0);
}

TEST(ParseValue, Uint8MaxValue) {
    auto result = parse_value<uint8_t>("255");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 255);
}

TEST(ParseValue, Uint8OverMaxIsError) {
    auto result = parse_value<uint8_t>("256");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"256\"");
}

TEST(ParseValue, Uint8MinusIsError) {
    auto result = parse_value<uint8_t>("-1");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"-1\"");
}

// ============================================================
// double и float — все четыре ветки ошибок
// ============================================================

TEST(ParseValue, DoubleFraction) {
    auto result = parse_value<double>("3.14");
    ASSERT_TRUE(result.has_value());
    EXPECT_DOUBLE_EQ(*result, 3.14);
}

TEST(ParseValue, DoubleExponent) {
    auto result = parse_value<double>("2.5e2");
    ASSERT_TRUE(result.has_value());
    EXPECT_DOUBLE_EQ(*result, 250.0);
}

TEST(ParseValue, DoubleNegative) {
    auto result = parse_value<double>("-0.5");
    ASSERT_TRUE(result.has_value());
    EXPECT_DOUBLE_EQ(*result, -0.5);
}

TEST(ParseValue, FloatSimple) {
    auto result = parse_value<float>("1.5");
    ASSERT_TRUE(result.has_value());
    EXPECT_FLOAT_EQ(*result, 1.5f);
}

TEST(ParseValue, FloatingNotANumber) {
    auto result = parse_value<double>("abc");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"abc\"");
}

TEST(ParseValue, FloatingEmptyIsError) {
    auto result = parse_value<double>("");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"\"");
}

TEST(ParseValue, FloatingOnlySpacesIsError) {
    auto result = parse_value<double>("   ");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"\"");
}

TEST(ParseValue, FloatingTrailingCharacters) {
    auto result = parse_value<double>("1.2.3");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Trailing characters after value: \"1.2.3\"");
}

TEST(ParseValue, FloatingOutOfRange) {
    auto result = parse_value<double>("1e999");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"1e999\"");
}

// ============================================================
// Типы вне поддержки (последняя ветка else функции parse_value)
// ============================================================

TEST(ParseValue, BoolIsUnsupported) {
    // bool исключён из числовой ветки и попадает в else.
    auto result = parse_value<bool>("1");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unsupported type for parse_value");
}

TEST(ParseValue, VoidPtrIsUnsupported) {
    auto result = parse_value<void *>("anything");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unsupported type for parse_value");
}

namespace unsupported_type_test {
struct Dummy {};
}  // namespace unsupported_type_test

TEST(ParseValue, CustomTypeIsUnsupported) {
    auto result = parse_value<unsupported_type_test::Dummy>("x");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unsupported type for parse_value");
}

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

// {%f} с целым — симметричный сценарий несовместимости.
TEST(ParseValueWithFormat, FloatSpecifierWithIntTypeIsError) {
    auto result = parse_value_with_format<int>("3.14", "%f");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Type mismatch for specifier: \"%f\"");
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
    auto result = parse_value_with_format<unsupported_type_test::Dummy>("x", "");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unsupported type for parse_value_with_format");
}
