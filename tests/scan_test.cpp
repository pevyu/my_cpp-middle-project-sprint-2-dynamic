#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "parse.hpp"
#include "scan.hpp"

using stdx::details::parse_value;

namespace {
// Контракт набора перегрузок values(): фиксируется на этапе компиляции.
// Без перегрузки && у rvalue-объекта выберется const &-версия и тип
// результата будет const tuple<int>& — сборка сломается, а не промолчит.
static_assert(std::is_same_v<decltype(std::declval<stdx::details::scan_result<int> &&>().values()), std::tuple<int>>);
static_assert(std::is_same_v<decltype(std::declval<stdx::details::scan_result<int> &>().values()), std::tuple<int> &>);
static_assert(std::is_same_v<decltype(std::declval<const stdx::details::scan_result<int> &>().values()),
                             const std::tuple<int> &>);
}  // namespace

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

// ============================================================
// char — ровно один символ после обрезки, иначе ошибка
// ============================================================

TEST(ParseValue, CharSingle) {
    auto result = parse_value<char>("B");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 'B');
}

TEST(ParseValue, CharTrimsSpaces) {
    auto result = parse_value<char>("  B ");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 'B');
}

TEST(ParseValue, CharTwoCharsIsError) {
    auto result = parse_value<char>("ab");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Expected a single character, got: \"ab\"");
}

TEST(ParseValue, CharNumericStringIsError) {
    // "66" не превращается в символ с кодом 66 — char парсится только как символ
    auto result = parse_value<char>("66");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Expected a single character, got: \"66\"");
}

TEST(ParseValue, CharEmptyIsError) {
    auto result = parse_value<char>("");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Expected a single character, got: \"\"");
}

TEST(ParseValue, CharOnlySpacesIsError) {
    auto result = parse_value<char>("   ");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Expected a single character, got: \"\"");
}

// ============================================================
// int — все четыре ветки ошибок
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

TEST(ParseValue, IntOutOfRange) {
    auto result = parse_value<int>("99999999999999");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"99999999999999\"");
}

// ============================================================
// unsigned — минус отклоняется, переполнение ловится
// ============================================================

TEST(ParseValue, UnsignedSimple) {
    auto result = parse_value<unsigned>("100");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 100u);
}

TEST(ParseValue, UnsignedMinusIsError) {
    auto result = parse_value<unsigned>("-5");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Cannot parse value: \"-5\"");
}

TEST(ParseValue, UnsignedOutOfRange) {
    auto result = parse_value<unsigned>("99999999999");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"99999999999\"");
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

TEST(ParseValue, Int8OutOfRange) {
    auto result = parse_value<int8_t>("200");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Value out of range: \"200\"");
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
// scan — сквозные сценарии
// ============================================================

namespace {

bool message_contains(const stdx::details::scan_error &err, std::string_view part) {
    return err.message.find(part) != std::string::npos;
}

}  // namespace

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

TEST(Scan, SameTypeRepeated) {
    auto result = stdx::scan<int, int, int>("1 2 3", "{} {} {}");
    ASSERT_TRUE(result.has_value());
    const auto &values = result->values();
    EXPECT_EQ(std::get<0>(values), 1);
    EXPECT_EQ(std::get<1>(values), 2);
    EXPECT_EQ(std::get<2>(values), 3);
}

TEST(Scan, StringAndChar) {
    auto result = stdx::scan<std::string, char>("name = x", "{} = {%c}");
    ASSERT_TRUE(result.has_value());
    const auto &values = result->values();
    EXPECT_EQ(std::get<0>(values), "name");
    EXPECT_EQ(std::get<1>(values), 'x');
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

TEST(Scan, MorePlaceholdersThanTypes) {
    auto result = stdx::scan<int>("1 2", "{} {}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Placeholder count mismatch"));
    EXPECT_TRUE(message_contains(result.error(), "expected 1"));
    EXPECT_TRUE(message_contains(result.error(), "got 2"));
}

TEST(Scan, FewerPlaceholdersThanTypes) {
    auto result = stdx::scan<int, int>("1", "{}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Placeholder count mismatch"));
    EXPECT_TRUE(message_contains(result.error(), "expected 2"));
    EXPECT_TRUE(message_contains(result.error(), "got 1"));
}

// Ошибки с нижних уровней (parse_value, parse_conversion_specifier) должны
// дойти до вызывающего scan без потерь — возвращается исходная ошибка.

TEST(Scan, TypeMismatchPropagatesToCaller) {
    auto result = stdx::scan<int>("value", "{%f}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Type mismatch for specifier"));
}

TEST(Scan, UnknownSpecifierPropagatesToCaller) {
    auto result = stdx::scan<int>("1", "{%x}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Unknown conversion specifier"));
}

TEST(Scan, InvalidNumberPropagatesToCaller) {
    auto result = stdx::scan<int>("abc", "{}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Cannot parse value"));
}

TEST(Scan, AnchorNotFoundIsError) {
    auto result = stdx::scan<int>("hello world", "number {}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Unformatted text in input and format string are different"));
}

// Для строк в последний плейсхолдер входит вся оставшаяся подстрока.
// Для числовых типов наличие строки, не входящей в формат, даёт ошибку парсинга.
// Ведущий пробел перед якорем допустим, поэтому
// ошибка именно «Trailing characters», а не якорная.
TEST(Scan, TrailingTextIsParsingError) {
    auto result = stdx::scan<int>(" number 1 hello world", "number {}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Trailing characters after value"));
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

// Формат начинается с плейсхолдера и кончается им — минимум без якорей.
TEST(Scan, PlaceholderOnlyMatchesWholeInput) {
    auto result = stdx::scan<int>("42", "{}");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), 42);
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

// Плейсхолдер в сообщении об ошибке указывается в исходном виде — с процентом.
TEST(Scan, UnknownSpecifierErrorKeepsPercent) {
    auto result = stdx::scan<int>("42", "{%x}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), R"(Unknown conversion specifier: "%x")"));
}

// Контракт перегрузки &&: для rvalue scan_result values() отдаёт tuple по значению.
// Без &&-перегрузки срабатывает const &-версия и возвращает ссылку на поле
// временного объекта (dangling reference) — UB, для подтверждения теста
// требуется ASAN сборка кода (см. README.md).
TEST(Scan, RvalueValuesReturnsXref) {
    const auto &values = stdx::scan<int>("number 42", "number {}").value().values();
    EXPECT_EQ(std::get<0>(values), 42);
}
