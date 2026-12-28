// A number read from a text.
#pragma once

#include <charconv>
#include <optional>
#include <string_view>
#include <system_error>

namespace lucerna {

// The number that all of a text is; nothing where some of it is none, or the
// number is too large.
template <typename Number>
std::optional<Number> numberIn(std::string_view text, int base = 10) {
    Number number{};
    auto [at, failure] = std::from_chars(text.data(), text.data() + text.size(), number, base);
    if (failure != std::errc{} || at != text.data() + text.size()) return std::nullopt;
    return number;
}

}  // namespace lucerna
