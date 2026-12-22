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

TEST(ParseValue, StringViewEmptyIsOk) {
    auto result = parse_value<std::string_view>("");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "");
}

TEST(ParseValue, StringViewKeepsInnerSpaces) {
    auto result = parse_value<std::string_view>(" hello world  ");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "hello world");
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

TEST(ParseValue, UnsignedZero) {
    auto result = parse_value<unsigned>("0");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 0U);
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
// int64_t — явная проверка типа
// ============================================================

TEST(ParseValue, Int64MaxValue) {
    auto result = parse_value<int64_t>("9223372036854775807");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 9223372036854775807LL);
}

TEST(ParseValue, Int64MinValue) {
    auto result = parse_value<int64_t>("-9223372036854775808");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, -9223372036854775807LL - 1);
}

TEST(ParseValue, Int64OutOfRange) {
    auto result = parse_value<int64_t>("-9223372036854775809");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"-9223372036854775809\"");
}

// ============================================================
// uint64_t — максимум диапазона и его переполнение
// ============================================================

TEST(ParseValue, Uint64MaxValue) {
    auto result = parse_value<uint64_t>("18446744073709551615");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 18446744073709551615ULL);
}

TEST(ParseValue, Uint64OutOfRange) {
    auto result = parse_value<uint64_t>("18446744073709551616");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"18446744073709551616\"");
}

TEST(ParseValue, Uint64MinusIsError) {
    auto result = parse_value<uint64_t>("-1");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"-1\"");
}

// ============================================================
// int16_t / uint16_t — границы 16-битных типов
// ============================================================

TEST(ParseValue, Int16Boundaries) {
    auto min_value = parse_value<int16_t>("-32768");
    ASSERT_TRUE(min_value.has_value());
    EXPECT_EQ(*min_value, -32768);

    auto max_value = parse_value<int16_t>("32767");
    ASSERT_TRUE(max_value.has_value());
    EXPECT_EQ(*max_value, 32767);
}

TEST(ParseValue, Int16OutOfRange) {
    auto over = parse_value<int16_t>("32768");
    ASSERT_FALSE(over.has_value());
    EXPECT_EQ(over.error().message, "Value out of range: \"32768\"");

    auto under = parse_value<int16_t>("-32769");
    ASSERT_FALSE(under.has_value());
    EXPECT_EQ(under.error().message, "Value out of range: \"-32769\"");
}

TEST(ParseValue, Uint16Boundaries) {
    auto max_value = parse_value<uint16_t>("65535");
    ASSERT_TRUE(max_value.has_value());
    EXPECT_EQ(*max_value, 65535);
}

TEST(ParseValue, Uint16Zero) {
    auto result = parse_value<uint16_t>("0");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 0);
}

TEST(ParseValue, Uint16OutOfRange) {
    auto over = parse_value<uint16_t>("65536");
    ASSERT_FALSE(over.has_value());
    EXPECT_EQ(over.error().message, "Value out of range: \"65536\"");

    auto negative = parse_value<uint16_t>("-1");
    ASSERT_FALSE(negative.has_value());
    EXPECT_EQ(negative.error().message, "Cannot parse value: \"-1\"");
}

// ============================================================
// int32_t / uint32_t — границы 32-битных типов
// ============================================================

TEST(ParseValue, Int32Boundaries) {
    auto min_value = parse_value<int32_t>("-2147483648");
    ASSERT_TRUE(min_value.has_value());
    EXPECT_EQ(*min_value, -2147483648);

    auto max_value = parse_value<int32_t>("2147483647");
    ASSERT_TRUE(max_value.has_value());
    EXPECT_EQ(*max_value, 2147483647);
}

TEST(ParseValue, Int32OutOfRange) {
    auto over = parse_value<int32_t>("2147483648");
    ASSERT_FALSE(over.has_value());
    EXPECT_EQ(over.error().message, "Value out of range: \"2147483648\"");
}

TEST(ParseValue, Int32BelowMinIsError) {
    auto result = parse_value<int32_t>("-2147483649");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"-2147483649\"");
}

TEST(ParseValue, Uint32Boundaries) {
    auto max_value = parse_value<uint32_t>("4294967295");
    ASSERT_TRUE(max_value.has_value());
    EXPECT_EQ(*max_value, 4294967295U);
}

TEST(ParseValue, Uint32Zero) {
    auto result = parse_value<uint32_t>("0");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 0U);
}

TEST(ParseValue, Uint32OutOfRange) {
    auto over = parse_value<uint32_t>("4294967296");
    ASSERT_FALSE(over.has_value());
    EXPECT_EQ(over.error().message, "Value out of range: \"4294967296\"");
}

TEST(ParseValue, Uint32MinusIsError) {
    auto result = parse_value<uint32_t>("-1");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"-1\"");
}

// ============================================================
// float — переполнение float-ветки from_chars
// ============================================================

TEST(ParseValue, FloatOutOfRange) {
    auto result = parse_value<float>("3.5e38");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"3.5e38\"");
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

TEST(ParseValue, Int8BelowMinIsError) {
    auto result = parse_value<int8_t>("-129");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"-129\"");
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

TEST(ParseValue, FloatNegative) {
    auto result = parse_value<float>("-2.5");
    ASSERT_TRUE(result.has_value());
    EXPECT_FLOAT_EQ(*result, -2.5f);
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
    auto result = parse_value_with_format<unsupported_type_test::Dummy>("x", "");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unsupported type for parse_value_with_format");
}
