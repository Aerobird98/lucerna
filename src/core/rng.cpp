#include "rng.hpp"

#include <cstdio>
#include <limits>
#include <optional>

#include "number.hpp"

namespace lucerna {

Rng::Rng(std::uint64_t seed, std::uint64_t stream) {
    increment_ = (stream << 1u) | 1u;
    next();
    state_ += seed;
    next();
}

std::uint32_t Rng::next() {
    std::uint64_t old = state_;
    state_ = old * 6364136223846793005ULL + increment_;
    auto xorshifted = static_cast<std::uint32_t>(((old >> 18u) ^ old) >> 27u);
    auto rotation = static_cast<std::uint32_t>(old >> 59u);
    return (xorshifted >> rotation) | (xorshifted << ((-rotation) & 31u));
}

std::int64_t Rng::between(std::int64_t low, std::int64_t high) {
    if (high <= low) return low;
    auto span = static_cast<std::uint64_t>(high - low) + 1;
    auto draw = [&] { return (static_cast<std::uint64_t>(next()) << 32) | next(); };
    if (span == 0) return low + static_cast<std::int64_t>(draw());  // The whole 64-bit range.
    // Draws below a multiple of span, so that every value is as likely.
    std::uint64_t limit = std::numeric_limits<std::uint64_t>::max() - std::numeric_limits<std::uint64_t>::max() % span;
    std::uint64_t value = draw();
    while (value >= limit) value = draw();
    return low + static_cast<std::int64_t>(value % span);
}

double Rng::unit() {
    std::uint64_t bits = (static_cast<std::uint64_t>(next()) << 21) ^ next();
    return static_cast<double>(bits & ((1ULL << 53) - 1)) / 9007199254740992.0;
}

std::string Rng::save() const {
    char text[33];
    std::snprintf(text, sizeof text, "%016llx%016llx", static_cast<unsigned long long>(state_),
                  static_cast<unsigned long long>(increment_));
    return text;
}

bool Rng::restore(std::string_view text) {
    if (text.size() != 32) return false;
    std::optional<std::uint64_t> state = numberIn<std::uint64_t>(text.substr(0, 16), 16);
    std::optional<std::uint64_t> increment = numberIn<std::uint64_t>(text.substr(16), 16);
    if (!state || !increment || (*increment & 1) == 0) return false;
    state_ = *state;
    increment_ = *increment;
    return true;
}

}  // namespace lucerna
