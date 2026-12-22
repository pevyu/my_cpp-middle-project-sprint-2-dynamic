#include <gtest/gtest.h>

#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "scan.hpp"

// Ссылки запрещены заданием: фиксируем на этапе компиляции.
// Прямой вызов scan<int&> не компилируется GCC.
// Поэтому проверяем сам концепт.
static_assert(!scan_type<int &>);
static_assert(!scan_type<int &&>);
static_assert(scan_type<int>);
static_assert(scan_type<const double>);

// Контракт набора перегрузок values(): фиксируется на этапе компиляции.
// Без перегрузки && у rvalue-объекта выберется const &-версия и тип
// результата будет const tuple<int>& — сборка сломается, а не промолчит.
static_assert(std::is_same_v<decltype(std::declval<stdx::details::scan_result<int> &&>().values()), std::tuple<int>>);
static_assert(std::is_same_v<decltype(std::declval<stdx::details::scan_result<int> &>().values()), std::tuple<int> &>);
static_assert(std::is_same_v<decltype(std::declval<const stdx::details::scan_result<int> &>().values()),
                             const std::tuple<int> &>);

// ============================================================
// scan — сквозные сценарии
// ============================================================

namespace {

bool message_contains(const stdx::details::scan_error &err, std::string_view part) {
    return err.message.find(part) != std::string::npos;
}

}  // namespace

// ============================================================
// Happy path — типовые сценарии без ошибок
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

TEST(Scan, UnsignedSpecifierTypeMismatch) {
    auto result = stdx::scan<int>("42", "{%u}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Type mismatch for specifier"));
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

// char не входит в список поддерживаемых типов: сквозной сценарий ошибки.
TEST(Scan, CharTypeIsUnsupported) {
    auto result = stdx::scan<char>("x", "{}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Unsupported type for parse_value_with_format"));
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

// ============================================================
// Ошибки формата — несоответствие числа плейсхолдеров и типов
// ============================================================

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

// ============================================================
// Пробрасывание ошибок с нижних уровней (parse_value,
// parse_conversion_specifier) — scan возвращает исходную ошибку
// ============================================================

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

TEST(Scan, OutOfRangePropagatesToCaller) {
    auto result = stdx::scan<int>("number 99999999999999", "number {}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Value out of range"));
}

TEST(Scan, FloatingOutOfRangePropagatesToCaller) {
    auto result = stdx::scan<double>("value 1e999", "value {}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Value out of range"));
}

TEST(Scan, TrailingCharactersPropagatesToCaller) {
    auto result = stdx::scan<int>("number 12abc", "number {}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Trailing characters after value"));
}

// Плейсхолдер в сообщении об ошибке указывается в исходном виде — с процентом.
TEST(Scan, UnknownSpecifierErrorKeepsPercent) {
    auto result = stdx::scan<int>("42", "{%x}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), R"(Unknown conversion specifier: "%x")"));
}

TEST(Scan, InvalidNumberPropagatesToCaller) {
    auto result = stdx::scan<int>("abc", "{}");
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(message_contains(result.error(), "Cannot parse value"));
}

// ============================================================
// Якоря — позиция в формате и поведение при несовпадении
// ============================================================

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

// ============================================================
// Контракт accessor'ов scan_result (values &&)
// ============================================================

// Контракт перегрузки &&: для rvalue scan_result values() отдаёт tuple по значению.
// Без &&-перегрузки срабатывает const &-версия и возвращает ссылку на поле
// временного объекта (dangling reference) — UB, для подтверждения теста
// требуется ASAN сборка кода (см. README.md).
TEST(Scan, RvalueValuesReturnsXref) {
    const auto &values = stdx::scan<int>("number 42", "number {}").value().values();
    EXPECT_EQ(std::get<0>(values), 42);
}

TEST(Scan, ConstQualifiedTypes) {
    auto result = stdx::scan<const int, const double>("a: 7 b: 2.5", "a: {} b: {}");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), 7);
    EXPECT_EQ(std::get<1>(result->values()), 2.5);
}

TEST(Scan, ConstQualifiedStringTypes) {
    auto result = stdx::scan<const std::string, const std::string_view>("name = alice", "{} = {}");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), "name");
    EXPECT_EQ(std::get<1>(result->values()), "alice");
}
