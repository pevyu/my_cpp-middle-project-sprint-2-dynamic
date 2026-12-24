#pragma once

#include <expected>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "parse.hpp"
#include "types.hpp"

namespace stdx::details {

// Собирает извлеченные значения в tuple: тип Ts[i] парсится из input_parts[i] с учётом
// спецификаторов format_parts[i]. Первая же ошибка парсинга прерывает всю
// сборку. База рекурсии — if constexpr (sizeof...(Rest) == 0), отдельная
// не-шаблонная перегрузка не сработает: вызов build_result<> с пустым
// пакетом ищет только шаблоны.

template <typename T, typename... Rest>
std::expected<std::tuple<T, Rest...>, scan_error> build_result(const std::vector<std::string_view> &format_parts,
                                                               const std::vector<std::string_view> &input_parts,
                                                               size_t index) {
    auto head = parse_value_with_format<std::remove_cv_t<T>>(input_parts[index], format_parts[index]);
    if (!head.has_value()) {
        return std::unexpected(head.error());
    }

    if constexpr (sizeof...(Rest) == 0) {
        return std::tuple<T>{std::move(*head)};
    } else {
        auto tail = build_result<Rest...>(format_parts, input_parts, index + 1);
        if (!tail.has_value()) {
            return std::unexpected(tail.error());
        }
        return std::tuple_cat(std::tuple<T>{std::move(*head)}, std::move(*tail));
    }
}

}  // namespace stdx::details

namespace stdx {

// Whitelist типов, которые scan умеет парсить; всё прочее — приводит scan_error.
// Ссылочные типы сюда не входят: проверка идёт по cv-снятым типам.
template <typename T>
concept supported_type = details::is_supported_type_v<T>;

// Неподдерживаемые типы, включая ссылочные, дают scan_error в рантайме.
// Перед проверкой cv-квалификаторы снимаются: const std::string остаётся поддерживаемым.
// Ветка else отброшена на компиляции: expected от ссылочного типа не инстанцируется.
template <typename... Ts>
std::expected<details::scan_result<Ts...>, details::scan_error> scan(std::string_view input, std::string_view format) {
    if constexpr (((!supported_type<std::remove_cv_t<Ts>>) || ...)) {
        return std::unexpected(details::scan_error{"Unsupported type in scan"});
    } else {
        const auto sources = details::parse_sources<Ts...>(input, format);
        if (!sources.has_value()) {
            return std::unexpected(sources.error());
        }

        const auto &[format_parts, input_parts] = *sources;
        if (format_parts.size() != sizeof...(Ts)) {
            std::string message = "Placeholder count mismatch: expected ";
            message += std::to_string(sizeof...(Ts));
            message += ", got ";
            message += std::to_string(format_parts.size());
            return std::unexpected(details::scan_error{std::move(message)});
        }

        // Для пустого пакета — возвращается пустой результат.
        // build_result при пустом Ts... не компилируется
        // (вызов build_result<> без типов не имеет перегрузки),
        // поэтому ветка с этим вызовом охраняется с помощью if constexpr.
        if constexpr (sizeof...(Ts) == 0) {
            return details::scan_result<Ts...>{std::tuple<>{}};
        } else {
            auto values = details::build_result<Ts...>(format_parts, input_parts, 0);
            if (!values.has_value()) {
                return std::unexpected(values.error());
            }
            return details::scan_result<Ts...>{std::move(*values)};
        }
    }
}

}  // namespace stdx
