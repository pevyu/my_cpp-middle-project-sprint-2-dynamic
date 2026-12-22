#include <gtest/gtest.h>

#include <string>
#include <string_view>

#include "scan.hpp"

// Ссылки запрещены заданием: фиксируем на этапе компиляции.
// Прямой вызов scan<int&> не компилируется GCC.
// Поэтому проверяем сам концепт.
static_assert(!scan_type<int &>);
static_assert(!scan_type<int &&>);
static_assert(scan_type<int>);
static_assert(scan_type<const double>);

// ============================================================
// scan — happy path: типовые сценарии без ошибок
// ============================================================

TEST(Scan, SinglePlaceholderString) {
    auto result = stdx::scan<std::string>("number", "{}");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), "number");
}

TEST(Scan, IntAndDouble) {
    auto result = stdx::scan<int, double>("I want to sum 42 and 3.14 numbers.", "I want to sum {} and {%f} numbers.");
    ASSERT_TRUE(result.has_value());
    const auto &values = result->values();
    EXPECT_EQ(std::get<0>(values), 42);
    EXPECT_DOUBLE_EQ(std::get<1>(values), 3.14);
}

// Явные формы {%d} и {%s} наравне с {} — смешанный сценарий с якорем между значениями.
TEST(Scan, ExplicitSpecifiersMixed) {
    auto result = stdx::scan<int, std::string>("id 42 name alice", "id {%d} name {}");
    ASSERT_TRUE(result.has_value());
    const auto &values = result->values();
    EXPECT_EQ(std::get<0>(values), 42);
    EXPECT_EQ(std::get<1>(values), "alice");
}

// Явная форма {%u} — беззнаковые целые: принимает беззнаковый тип,
// отвергает знаковый с ошибкой несовместимости.
TEST(Scan, UnsignedSpecifierParsesUnsigned) {
    auto result = stdx::scan<unsigned>("42", "{%u}");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), 42u);
}

// Явная строковая форма {%s} — синоним {}: съедает весь вход.
TEST(Scan, ExplicitStringSpecifierConsumesAllInput) {
    auto result = stdx::scan<std::string>("hello world", "{%s}");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), "hello world");
}

TEST(Scan, ExplicitStringSpecifierConsumesRemainingInput) {
    auto result = stdx::scan<std::string>("hello world, how are you?", "hello {%s}");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), "world, how are you?");
}

// Строковый плейсхолдер между якорями: захватывает всё до следующего якоря,
// пробелы по краям обрезаются.
TEST(Scan, StringPlaceholderBetweenAnchorsCapturesMiddle) {
    auto result = stdx::scan<std::string>("hello  world, how are you?", "hello{%s} are you?");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), "world, how");
}

TEST(Scan, StringViewLikeString) {
    auto result = stdx::scan<std::string_view, std::string_view>("name = alice", "{} = {%s}");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), "name");
    EXPECT_EQ(std::get<1>(result->values()), "alice");
}

TEST(Scan, SameTypeRepeated) {
    auto result = stdx::scan<int, int, int>("1 2 3", "{} {} {}");
    ASSERT_TRUE(result.has_value());
    const auto &values = result->values();
    EXPECT_EQ(std::get<0>(values), 1);
    EXPECT_EQ(std::get<1>(values), 2);
    EXPECT_EQ(std::get<2>(values), 3);
}

TEST(Scan, TrimsSpacesAroundValues) {
    auto result = stdx::scan<int, double>("a:   7   b:   2.5", "a: {} b: {%f}");
    ASSERT_TRUE(result.has_value());
    const auto &values = result->values();
    EXPECT_EQ(std::get<0>(values), 7);
    EXPECT_DOUBLE_EQ(std::get<1>(values), 2.5);
}

TEST(Scan, EmptyPackNoPlaceholders) {
    auto result = stdx::scan<>("nothing to parse", "nothing to parse");
    ASSERT_TRUE(result.has_value());
}

// Формат начинается с плейсхолдера и кончается им — минимум без якорей.
TEST(Scan, PlaceholderOnlyMatchesWholeInput) {
    auto result = stdx::scan<int>("42", "{}");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), 42);
}
