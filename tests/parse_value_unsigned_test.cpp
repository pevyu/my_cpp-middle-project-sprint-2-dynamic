#include <gtest/gtest.h>

#include <cstdint>

#include "parse.hpp"

using stdx::details::parse_value;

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
// uint8_t — это unsigned char: числовая ветка, НЕ plain char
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
// uint16_t — ноль, максимум и его переполнение
// ============================================================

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
// uint32_t — ноль, максимум и его переполнение
// ============================================================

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
