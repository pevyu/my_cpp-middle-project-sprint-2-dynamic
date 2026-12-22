#include <gtest/gtest.h>

#include <string>
#include <string_view>

#include "scan.hpp"

namespace {

bool message_contains(const stdx::details::scan_error &err, std::string_view part) {
    return err.message.find(part) != std::string::npos;
}

}  // namespace

// ============================================================
// Якоря — позиция в формате и поведение при несовпадении
// ============================================================

TEST(Scan, AnchorNotFoundIsError) {
    auto result = stdx::scan<int>("hello world", "number {}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Unformatted text in input and format string are different"));
}

// Якорь в начале формата: "number {}"
TEST(Scan, AnchorAtBeginningParsesValue) {
    auto result = stdx::scan<int>("number 42", "number {}");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), 42);
}

// Якоря в середине формата — между двумя плейсхолдерами
TEST(Scan, AnchorInMiddleParsesValues) {
    auto result = stdx::scan<int, int>("id 7 and 9 ok", "id {} and {} ok");
    ASSERT_TRUE(result.has_value());
    const auto &values = result->values();
    EXPECT_EQ(std::get<0>(values), 7);
    EXPECT_EQ(std::get<1>(values), 9);
}

// Якорь в конце формата: "{} items" — хвост входа обязан совпасть с "items"
TEST(Scan, AnchorAtEndMatchesTail) {
    auto result = stdx::scan<int>("42 items", "{} items");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), 42);
}

// Якорь в конце не совпал — ошибка наравне с несовпадением в начале
TEST(Scan, AnchorAtEndMismatchIsError) {
    auto result = stdx::scan<int>("42 apples", "{} items");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Unformatted text in input and format string are different"));
}

// Якорь в конце совпал, но после него остался текст — ошибка,
// а не молчаливое отбрасывание хвоста.
TEST(Scan, AnchorAtEndWithExtraInputIsError) {
    auto result = stdx::scan<int>("42 items and apples", "{} items");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Unformatted text in input and format string are different"));
}

// Хвост из одних пробелов после последнего якоря допустим.
TEST(Scan, AnchorAtEndTrailingSpacesTolerated) {
    auto result = stdx::scan<int>("42 items   ", "{} items");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), 42);
}

// Текст до первого якоря — ошибка, а не молчаливое отбрасывание префикса.
TEST(Scan, GarbagePrefixBeforeAnchorIsError) {
    auto result = stdx::scan<int>("garbage number 1", "number {}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Unformatted text in input and format string are different"));
}

// Ведущие пробелы перед первым якорем допустимы — допуск явный,
// а не побочный эффект работы find.
TEST(Scan, LeadingSpacesBeforeAnchorTolerated) {
    auto result = stdx::scan<int>("  number 42", "number {}");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), 42);
}

// Формат без плейсхолдеров: вход обязан совпасть с ним целиком.
TEST(Scan, NoPlaceholdersMismatchIsError) {
    auto result = stdx::scan<>("garbage nothing", "nothing");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Unformatted text in input and format string are different"));
}

// Формат начинается с плейсхолдера, якорь после него.
// Значение — всё до якоря, включая ведущий текст входа.
TEST(Scan, LeadingPlaceholderParsesValue) {
    auto result = stdx::scan<std::string>("There are 42 apples", "{} apples");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), "There are 42");
}

// Формат кончается плейсхолдером — если тип плейсхолдера - строка,
// то вся подстрока попадает в распарсенное значение
TEST(Scan, StringConsumesRemainingInput) {
    auto result = stdx::scan<std::string>("number 1 hello", "number {}");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), "1 hello");
}

// Несовпадение якоря после начального плейсхолдера — ошибка.
TEST(Scan, LeadingPlaceholderAnchorMismatchIsError) {
    auto result = stdx::scan<int>("42 apples", "{} items");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Unformatted text in input and format string are different"));
}
