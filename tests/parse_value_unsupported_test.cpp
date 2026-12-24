#include <gtest/gtest.h>

#include "parse.hpp"

using stdx::details::parse_value;

// ============================================================
// Типы вне поддержки (последняя ветка else функции parse_value)
// ============================================================

namespace {

struct Dummy {};

}  // namespace

TEST(ParseValue, CharIsUnsupported) {
    // char не входит в список типов задания: строки, целые и плавающие — без char.
    auto result = parse_value<char>("B");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unsupported type for parse_value");
}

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

TEST(ParseValue, CustomTypeIsUnsupported) {
    auto result = parse_value<Dummy>("x");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unsupported type for parse_value");
}
