#include <gtest/gtest.h>

#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "scan.hpp"

// Контракт набора перегрузок values(): фиксируется на этапе компиляции.
// Без перегрузки && у rvalue-объекта выберется const &-версия и тип
// результата будет const tuple<int>& — сборка сломается, а не промолчит.
static_assert(std::is_same_v<decltype(std::declval<stdx::details::scan_result<int> &&>().values()), std::tuple<int>>);
static_assert(std::is_same_v<decltype(std::declval<stdx::details::scan_result<int> &>().values()), std::tuple<int> &>);
static_assert(std::is_same_v<decltype(std::declval<const stdx::details::scan_result<int> &>().values()),
                             const std::tuple<int> &>);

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

TEST(Scan, ReferenceTypeGivesError) {
    // Ссылки — неподдерживаемый тип: ошибка в рантайме, а не на этапе компиляции.
    auto result = stdx::scan<int &>("42", "{}");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().message, "Unsupported type in scan");
}
