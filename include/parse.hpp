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

inline std::string_view trim_spaces(std::string_view s) noexcept {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) {
        s.remove_prefix(1);
    }
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) {
        s.remove_suffix(1);
    }
    return s;
}

// Классификация типа по букве спецификатора:
// 'd' — знаковые целые, 'u' — беззнаковые целые, 'f' — плавающие,
// 's' — string, 'c' — char, '\0' — не поддерживается.

template <typename T>
inline constexpr char type_spec = [] {
    if constexpr (std::is_same_v<T, std::string>) {
        return 's';
    } else if constexpr (std::is_same_v<T, char>) {
        return 'c';
    } else if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
        return std::is_unsigned_v<T> ? 'u' : 'd';
    } else if constexpr (std::is_floating_point_v<T>) {
        return 'f';
    } else {
        return '\0';
    }
}();

template <typename T>
inline constexpr bool is_supported_type_v = type_spec<T> != '\0';

// Спецификатор конвертации: содержимое плейсхолдера {}.
// Пустой плейсхолдер "{}" разрешён для любого поддерживаемого типа,
// непустой обязан начинаться с '%' (как в scanf) и содержать одну букву:
// 'd' — знаковые целые, 'u' — беззнаковые целые, 'f' — плавающие, 's' — строки, 'c' — символы.

struct conversion_specifier {
    bool is_empty = true;  // "{}" — спецификатор не задан
    char spec = '\0';      // 'd', 'u', 'f', 's', 'c'
};

// Разбор содержимого плейсхолдера.
// Ошибка, если внутри {} не распознанный спецификатор.

inline std::expected<conversion_specifier, scan_error> parse_conversion_specifier(std::string_view fmt) {
    if (fmt.empty()) {
        return conversion_specifier{};
    }

    const std::string_view original_fmt = fmt;  // для сообщения об ошибке — с процентом
    if (fmt.front() == '%') {
        fmt.remove_prefix(1);
    }
    if (fmt.size() == 1 &&
        (fmt.front() == 'd' || fmt.front() == 'u' || fmt.front() == 'f' || fmt.front() == 's' ||
         fmt.front() == 'c')) {
        return conversion_specifier{false, fmt.front()};
    }
    return std::unexpected(
        scan_error{std::string{"Unknown conversion specifier: \""} + std::string{original_fmt} + "\""});
}

// Функция для конвертации подстроки исходных данных в конкретный тип.
// Поддерживает целые и вещественные числа, std::string и char.
// Ошибки разбора возвращаются значением (std::unexpected),
// исключения как механизм сигнализации ошибок не используются.
template <typename T>
std::expected<T, scan_error> parse_value(std::string_view input) {
    input = trim_spaces(input);

    if constexpr (std::is_same_v<T, std::string>) {
        return std::string(input);
    } else if constexpr (std::is_same_v<T, char>) {
        if (input.size() != 1) {
            return std::unexpected(
                scan_error{std::string{"Expected a single character, got: \""} + std::string{input} + "\""});
        }
        return input.front();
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

// Проверка совместимости разобранного спецификатора с типом.
// Возвращает тот же spec — чтобы продолжить цепочку.

template <typename T>
std::expected<conversion_specifier, scan_error> check_type_compatibility(const conversion_specifier &spec,
                                                                         std::string_view fmt) {
    if (spec.is_empty || spec.spec == type_spec<T>) {
        return spec;
    }
    return std::unexpected(scan_error{std::string{"Type mismatch for specifier: \""} + std::string{fmt} + "\""});
}

// Функция для парсинга значения с учетом спецификатора формата.
// Возвращает ошибку, если тип и спецификатор конвертации несовместимы.

template <typename T>
std::expected<T, scan_error> parse_value_with_format(std::string_view input, std::string_view fmt) {
    if constexpr (!is_supported_type_v<T>) {
        return std::unexpected(scan_error{"Unsupported type for parse_value_with_format"});
    }
    return parse_conversion_specifier(fmt)
        .and_then([&fmt](const conversion_specifier &spec) { return check_type_compatibility<T>(spec, fmt); })
        .and_then([&input](const conversion_specifier &) { return parse_value<T>(input); });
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

            // Вход обязан начинаться с первого якоря. Ведущие пробелы стерпелись —
            // единообразно с trim_spaces; любой другой префикс молча терять нельзя.
            if (start == 0) {
                input = trim_spaces(input);
            }

            auto pos = input.find(between);
            if (pos == std::string_view::npos || (start == 0 && pos != 0)) {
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
        // Формат без плейсхолдеров: вход обязан совпасть с ним целиком
        // (пробелы по краям стерпелись).
        if (start == 0) {
            if (trim_spaces(input) != remaining_format) {
                return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
            }
            return std::pair{format_parts, input_parts};
        }

        auto pos = input.find(remaining_format);

        // Якорь не найден либо после него остался непробельный хвост —
        // в обоих случаях якорная ошибка. Пробельный хвост допустим.
        if (pos == std::string_view::npos || !trim_spaces(input.substr(pos + remaining_format.size())).empty()) {
            return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
        }

        input_parts.emplace_back(input.substr(0, pos));
    } else {
        input_parts.emplace_back(input);
    }
    return std::pair{format_parts, input_parts};
}

}  // namespace stdx::details
