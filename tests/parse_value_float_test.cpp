#include <gtest/gtest.h>

#include "parse.hpp"

using stdx::details::parse_value;

// ============================================================
// double и float — happy path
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

// ============================================================
// double и float — все четыре ветки ошибок
// ============================================================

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
// float — переполнение float-ветки from_chars
// ============================================================

TEST(ParseValue, FloatOutOfRange) {
    auto result = parse_value<float>("3.5e38");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"3.5e38\"");
}
