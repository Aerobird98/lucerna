// A colour of a cell: red, green and blue, 0 to 255 each.
#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace lucerna {

struct Color {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;

    friend constexpr bool operator==(Color, Color) = default;

    // 0xRRGGBB, as a script writes a colour in a number.
    static constexpr Color fromHex(std::uint32_t rgb) {
        return Color{static_cast<std::uint8_t>((rgb >> 16) & 0xff),
                     static_cast<std::uint8_t>((rgb >> 8) & 0xff),
                     static_cast<std::uint8_t>(rgb & 0xff)};
    }

    // "#rgb" or "#rrggbb"; nothing for anything else.
    static std::optional<Color> parse(std::string_view text);
};

inline constexpr Color kWhite = Color::fromHex(0xffffff);
inline constexpr Color kBlack = Color::fromHex(0x000000);

}  // namespace lucerna
