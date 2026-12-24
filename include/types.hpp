#pragma once

#include <string>
#include <tuple>

namespace stdx::details {

// Класс для хранения ошибки неуспешного сканирования

struct scan_error {
    std::string message;
};

// Шаблонный класс для хранения результатов успешного сканирования

template <typename... Ts>
struct scan_result {
    std::tuple<Ts...> values_;

    [[nodiscard]] std::tuple<Ts...> &values() & noexcept { return values_; }
    [[nodiscard]] const std::tuple<Ts...> &values() const & noexcept { return values_; }
    [[nodiscard]] std::tuple<Ts...> values() && noexcept { return std::move(values_); }
};

}  // namespace stdx::details
