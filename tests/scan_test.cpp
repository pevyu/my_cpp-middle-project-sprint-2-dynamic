#include <gtest/gtest.h>

#include <cstdint>
#include <string>

#include "parse.hpp"
#include "scan.hpp"

using stdx::details::parse_value;

// ============================================================
// std::string — единственная ветка без сценария ошибки
// ============================================================

TEST(ParseValueString, Simple) {
    auto result = parse_value<std::string>("alice");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "alice");
}

TEST(ParseValueString, TrimsEdgeSpaces) {
    auto result = parse_value<std::string>("  bob ");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "bob");
}

TEST(ParseValueString, KeepsInnerSpaces) {
    auto result = parse_value<std::string>(" hello world  ");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "hello world");
}

TEST(ParseValueString, EmptyIsOk) {
    auto result = parse_value<std::string>("");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "");
}

TEST(ParseValueString, OnlySpacesBecomesEmpty) {
    auto result = parse_value<std::string>("   ");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "");
}

// ============================================================
// char — ровно один символ после обрезки, иначе ошибка
// ============================================================

TEST(ParseValueChar, SingleChar) {
    auto result = parse_value<char>("B");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 'B');
}

TEST(ParseValueChar, CharInSpaces) {
    auto result = parse_value<char>("  B ");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 'B');
}

TEST(ParseValueChar, TwoCharsIsError) {
    auto result = parse_value<char>("ab");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Expected a single character, got: \"ab\"");
}

TEST(ParseValueChar, NumericStringIsNotParsedAsCode) {
    // "66" не превращается в символ с кодом 66 — char парсится только как символ
    auto result = parse_value<char>("66");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Expected a single character, got: \"66\"");
}

TEST(ParseValueChar, EmptyCharIsError) {
    auto result = parse_value<char>("");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Expected a single character, got: \"\"");
}

TEST(ParseValueChar, OnlySpacesIsError) {
    auto result = parse_value<char>("   ");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Expected a single character, got: \"\"");
}

// ============================================================
// int — все четыре ветки ошибок
// ============================================================

TEST(ParseValueInt, Positive) {
    auto result = parse_value<int>("42");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 42);
}

TEST(ParseValueInt, Negative) {
    auto result = parse_value<int>("-15");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, -15);
}

TEST(ParseValueInt, Zero) {
    auto result = parse_value<int>("0");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 0);
}

TEST(ParseValueInt, TrimsSpaces) {
    auto result = parse_value<int>("  7  ");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 7);
}

TEST(ParseValueInt, NotANumber) {
    auto result = parse_value<int>("hello");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"hello\"");
}

TEST(ParseValueInt, EmptyIsError) {
    auto result = parse_value<int>("");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"\"");
}

TEST(ParseValueInt, OnlySpacesIsError) {
    auto result = parse_value<int>("   ");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"\"");
}

TEST(ParseValueInt, TrailingCharacters) {
    auto result = parse_value<int>("12abc");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Trailing characters after value: \"12abc\"");
}

TEST(ParseValueInt, OutOfRange) {
    auto result = parse_value<int>("99999999999999");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"99999999999999\"");
}

// ============================================================
// unsigned — минус отклоняется, переполнение ловится
// ============================================================

TEST(ParseValueUnsigned, Simple) {
    auto result = parse_value<unsigned>("100");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 100u);
}

TEST(ParseValueUnsigned, MinusIsError) {
    auto result = parse_value<unsigned>("-5");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"-5\"");
}

TEST(ParseValueUnsigned, OutOfRange) {
    auto result = parse_value<unsigned>("99999999999");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"99999999999\"");
}

// ============================================================
// long long — широкий тип и его переполнение
// ============================================================

TEST(ParseValueLongLong, MaxValue) {
    auto result = parse_value<long long>("9223372036854775807");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 9223372036854775807LL);
}

TEST(ParseValueLongLong, OutOfRange) {
    auto result = parse_value<long long>("99999999999999999999999");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"99999999999999999999999\"");
}

// ============================================================
// int8_t — это signed char, но НЕ plain char: числовая ветка
// ============================================================

TEST(ParseValueInt8, Simple) {
    auto result = parse_value<int8_t>("100");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 100);
}

TEST(ParseValueInt8, Negative) {
    auto result = parse_value<int8_t>("-128");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, -128);
}

TEST(ParseValueInt8, OutOfRange) {
    auto result = parse_value<int8_t>("200");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"200\"");
}

// ============================================================
// double и float — все четыре ветки ошибок
// ============================================================

TEST(ParseValueDouble, Fraction) {
    auto result = parse_value<double>("3.14");
    ASSERT_TRUE(result.has_value());
    EXPECT_DOUBLE_EQ(*result, 3.14);
}

TEST(ParseValueDouble, Exponent) {
    auto result = parse_value<double>("2.5e2");
    ASSERT_TRUE(result.has_value());
    EXPECT_DOUBLE_EQ(*result, 250.0);
}

TEST(ParseValueDouble, Negative) {
    auto result = parse_value<double>("-0.5");
    ASSERT_TRUE(result.has_value());
    EXPECT_DOUBLE_EQ(*result, -0.5);
}

TEST(ParseValueFloat, Simple) {
    auto result = parse_value<float>("1.5");
    ASSERT_TRUE(result.has_value());
    EXPECT_FLOAT_EQ(*result, 1.5f);
}

TEST(ParseValueFloating, NotANumber) {
    auto result = parse_value<double>("abc");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"abc\"");
}

TEST(ParseValueFloating, EmptyIsError) {
    auto result = parse_value<double>("");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"\"");
}

TEST(ParseValueFloating, OnlySpacesIsError) {
    auto result = parse_value<double>("   ");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"\"");
}

TEST(ParseValueFloating, TrailingCharacters) {
    auto result = parse_value<double>("1.2.3");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Trailing characters after value: \"1.2.3\"");
}

TEST(ParseValueFloating, OutOfRange) {
    auto result = parse_value<double>("1e999");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"1e999\"");
}

// ============================================================
// Ветка else — типы вне поддержки
// ============================================================

TEST(ParseValueUnsupported, BoolFallsToElse) {
    // bool исключён из числовой ветки и попадает в else.
    auto result = parse_value<bool>("1");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unsupported type for parse_value");
}

TEST(ParseValueUnsupported, VoidPtrFallsToElse) {
    auto result = parse_value<void *>("anything");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unsupported type for parse_value");
}

namespace unsupported_type_test {
struct Dummy {};
}  // namespace unsupported_type_test

TEST(ParseValueUnsupported, CustomStructFallsToElse) {
    auto result = parse_value<unsupported_type_test::Dummy>("x");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unsupported type for parse_value");
}

// ============================================================
// scan — smoke-тест на текущем этапе.
// ============================================================

TEST(ScanTest, SimpleTest) {
    auto result = stdx::scan<std::string>("number", "{}");
    ASSERT_FALSE(result);
}
