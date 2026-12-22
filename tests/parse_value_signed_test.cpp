#include <gtest/gtest.h>

#include <cstdint>

#include "parse.hpp"

using stdx::details::parse_value;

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
// int16_t — границы 16-битного типа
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

// ============================================================
// int32_t — границы 32-битного типа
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
