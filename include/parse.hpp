#pragma once

#include <cctype>
#include <charconv>
#include <expected>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

#include "types.hpp"

namespace stdx::details {

// Обрезка пробельных символов по краям подстроки

inline std::string_view trim_spaces(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) {
        s.remove_prefix(1);
    }
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) {
        s.remove_suffix(1);
    }
    return s;
}

// Функция для конвертации подстроки исходных данных в конкретный тип.
// Поддерживает целые и вещественные числа, std::string и char.
// Исключений нет: все ошибки возвращаются через std::expected.

template <typename T>
std::expected<T, scan_error> parse_value(std::string_view input) {
    input = trim_spaces(input);

    if constexpr (std::is_same_v<T, std::string>) {
        return std::string(input);
    } else if constexpr (std::is_same_v<T, char>) {
        if (input.size() != 1 /* ровно один символ */) {
            return std::unexpected(
                scan_error{std::string{"Expected a single character, got: \""} + std::string{input} + "\""});
        }
        return input.front();  // ровно один символ после обрезки
    } else if constexpr ((std::is_integral_v<T> && !std::is_same_v<T, bool>) || std::is_floating_point_v<T>) {
        T result{};
        const auto [ptr, ec] = std::from_chars(input.data(), input.data() + input.size(), result);
        if (ec == std::errc::invalid_argument) {
            return std::unexpected(scan_error{std::string{"Cannot parse value: \""} + std::string{input} + "\""});
        }
        if (ec == std::errc::result_out_of_range) {
            return std::unexpected(scan_error{std::string{"Value out of range: \""} + std::string{input} + "\""});
        }
        if (ptr != input.data() + input.size()) {
            return std::unexpected(
                scan_error{std::string{"Trailing characters after value: \""} + std::string{input} + "\""});
        }
        return result;
    } else {
        return std::unexpected(scan_error{"Unsupported type for parse_value"});
    }
}

// Функция для парсинга значения с учетом спецификатора формата
// TODO: убрать заглушку, реализовать функционал

template <typename T>
std::expected<T, scan_error> parse_value_with_format(std::string_view input, std::string_view fmt) {
    return std::unexpected(scan_error{"Not implemented yet"});
}

// Функция для проверки корректности входных данных и выделения из обеих строк интересующих данных для парсинга
template <typename... Ts>
std::expected<std::pair<std::vector<std::string_view>, std::vector<std::string_view>>, scan_error>
parse_sources(std::string_view input, std::string_view format) {
    std::vector<std::string_view> format_parts;  // Части формата между {}
    std::vector<std::string_view> input_parts;
    size_t start = 0;
    while (true) {
        size_t open = format.find('{', start);
        if (open == std::string_view::npos) {
            break;
        }
        size_t close = format.find('}', open);
        if (close == std::string_view::npos) {
            break;
        }

        // Если между предыдущей } и текущей { есть текст,
        // проверяем его наличие во входной строке
        if (open > start) {
            std::string_view between = format.substr(start, open - start);
            auto pos = input.find(between);
            if (input.size() < between.size() || pos == std::string_view::npos) {
                return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
            }
            if (start != 0) {
                input_parts.emplace_back(input.substr(0, pos));
            }

            input = input.substr(pos + between.size());
        }

        // Сохраняем спецификатор формата (то, что между {})
        format_parts.push_back(format.substr(open + 1, close - open - 1));
        start = close + 1;
    }

    // Проверяем оставшийся текст после последней }
    if (start < format.size()) {
        std::string_view remaining_format = format.substr(start);
        auto pos = input.find(remaining_format);
        if (input.size() < remaining_format.size() || pos == std::string_view::npos) {
            return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
        }
        input_parts.emplace_back(input.substr(0, pos));
        input = input.substr(pos + remaining_format.size());
    } else {
        input_parts.emplace_back(input);
    }
    return std::pair{format_parts, input_parts};
}

}  // namespace stdx::details
