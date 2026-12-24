#pragma once

#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "parse.hpp"
#include "types.hpp"

namespace stdx::details {

template <typename... Ts, std::size_t... Is>
std::expected<std::tuple<Ts...>, scan_error> build_result_impl(std::index_sequence<Is...>,
                                                               const std::vector<std::string_view> &format_parts,
                                                               const std::vector<std::string_view> &input_parts) {
    // Braced-init-list вычисляется строго слева направо: порядок парсинга тот же,
    // что при последовательной раскрутке Ts... Пустой пакет не доходит сюда
    // (отсекается в scan).
    std::tuple<std::expected<std::remove_cv_t<Ts>, scan_error>...> parsed{
        parse_value_with_format<std::remove_cv_t<Ts>>(input_parts[Is], format_parts[Is])...};

    std::optional<scan_error> error;
    auto pick_error = [&]<std::size_t J>() {
        if (!error && !std::get<J>(parsed).has_value()) {
            error = std::move(std::get<J>(parsed).error());
        }
    };
    (pick_error.template operator()<Is>(), ...);

    if (error) {
        return std::unexpected(std::move(*error));
    }
    return std::tuple<Ts...>{std::move(std::get<Is>(parsed).value())...};
}

// Индексы задаёт std::index_sequence: элемент Is — позиция в Ts... и одновременно
// элемент format_parts и input_parts.
template <typename... Ts>
std::expected<std::tuple<Ts...>, scan_error> build_result(const std::vector<std::string_view> &format_parts,
                                                          const std::vector<std::string_view> &input_parts) {
    return build_result_impl<Ts...>(std::index_sequence_for<Ts...>{}, format_parts, input_parts);
}

}  // namespace stdx::details

namespace stdx {

// Whitelist типов, которые scan умеет парсить; всё прочее — приводит к scan_error.
// Проверка идёт по cv-снятым типам, поэтому const std::string остаётся поддерживаемым;
// ссылочные типы отбрасываются на компиляции: expected от ссылки не инстанцируется.
template <typename T>
concept supported_type = details::is_supported_type_v<T>;

template <typename... Ts>
[[nodiscard]] std::expected<details::scan_result<Ts...>, details::scan_error> scan(std::string_view input,
                                                                                   std::string_view format) {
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
            auto values = details::build_result<Ts...>(format_parts, input_parts);
            if (!values.has_value()) {
                return std::unexpected(values.error());
            }
            return details::scan_result<Ts...>{std::move(*values)};
        }
    }
}

}  // namespace stdx
