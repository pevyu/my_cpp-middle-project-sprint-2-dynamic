#include <gtest/gtest.h>

#include <string>
#include <string_view>

#include "parse.hpp"

using stdx::details::parse_value;

// ============================================================
// std::string и std::string_view — единственная ветка без сценария
// ошибки: любая подстрока валидна, вопрос только в обрезке краёв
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
