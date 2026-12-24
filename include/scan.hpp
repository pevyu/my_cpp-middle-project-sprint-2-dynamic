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

// Рекурсия по пакету типов: NTTP I — позиция в Ts..., она же индекс в format_parts
// и input_parts (размер сверён с sizeof...(Ts) в scan). Первая ошибка прерывает сборку.
template <std::size_t I, typename T, typename... Rest>
std::expected<std::tuple<T, Rest...>, scan_error> build_result(const std::vector<std::string_view> &format_parts,
                                                               const std::vector<std::string_view> &input_parts) {
    auto head = parse_value_with_format<std::remove_cv_t<T>>(input_parts[I], format_parts[I]);
    if (!head.has_value()) {
        return std::unexpected(head.error());
    }

    if constexpr (sizeof...(Rest) == 0) {
        return std::tuple<T>{std::move(*head)};
    } else {
        auto tail = build_result<I + 1, Rest...>(format_parts, input_parts);
        if (!tail.has_value()) {
            return std::unexpected(tail.error());
        }
        return std::tuple_cat(std::tuple<T>{std::move(*head)}, std::move(*tail));
    }
}

}  // namespace stdx::details

namespace stdx {

// Whitelist типов, которые scan умеет парсить; всё прочее — приводит к scan_error.
// Проверка идёт по cv-снятым типам, поэтому const std::string остаётся поддерживаемым;
// ссылочные типы отбрасываются на компиляции: expected от ссылки не инстанцируется.
template <typename T>
concept supported_type = details::is_supported_type_v<T>;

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

        // Пустой пакет: build_result<> не имеет перегрузки, поэтому ветка охраняется if constexpr.
        if constexpr (sizeof...(Ts) == 0) {
            return details::scan_result<Ts...>{std::tuple<>{}};
        } else {
            auto values = details::build_result<0, Ts...>(format_parts, input_parts);
            if (!values.has_value()) {
                return std::unexpected(values.error());
            }
            return details::scan_result<Ts...>{std::move(*values)};
        }
    }
}

}  // namespace stdx
