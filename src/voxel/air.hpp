// The air over a scene (scene.hpp) by day and by night: how the sky looks each way, what
// light falls from it and from the sun or the moon, and how what is far off fades into it.
// All of that is one formula, for light that the air throws aside once on its way: most of
// all the blue (Rayleigh), and the haze in it every colour, but hardly aside (Mie). So the
// sky is blue, and a low sun is red, whose light has lost that.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "../core/color.hpp"
#include "painter.hpp"

namespace lucerna {

class Air {
   public:
    // As it is when so much of the day is gone: at 0 it is midnight, at 0.25 the sun rises where
    // x is largest, and at 0.5 it is at its highest, where y is.
    explicit Air(double time);

    // The sky, as it shows that way, with the sun, the moon and the stars. It is a great box of
    // squares about it all, each of one tone, and they go over that from square to square.
    std::uint32_t sky(const std::array<float, 3> &way) const;
    // What is so far off from the eye, each way, fades into it.
    std::uint32_t far(std::uint32_t color, const std::array<float, 3> &off) const;

    // The light on a side of a voxel (Face, or kRimmed), 256 for its colour as it is: in that of
    // the sun, or the moon, or in the shade, and as open to the sky as of 16.
    static constexpr int kOpen = 16;
    const std::array<std::uint16_t, 3> &light(std::size_t face, bool lit, int open) const { return light_[face][lit ? 1 : 0][static_cast<std::size_t>(open)]; }
    // How much of the light of a lamp is still seen in that, of 256.
    int lamps() const { return lamps_; }
    // The way to what casts the shades, which are never longer than so many times as high as that is.
    static constexpr double kLongest = 4;
    const std::array<float, 3> &toward() const { return toward_; }

   private:
    // The sky has bands, by how high they are and by how near to the sun or to the moon; and
    // the squares of its box are so many from the middle of a side of that.
    static constexpr int kHighs = 32;
    static constexpr int kRings = 40;
    static constexpr int kSquares = 128;
    static constexpr int kFades = 256;
    // A square of it: which side it is on, and where there from the corner of that.
    struct Square {
        std::size_t side;
        std::array<int, 2> at;

        explicit Square(const std::array<float, 3> &way);
        std::array<float, 3> middle() const;
        std::size_t index() const { return (side * 2 * kSquares + static_cast<std::size_t>(at[1])) * 2 * kSquares + static_cast<std::size_t>(at[0]); }
    };
    static std::size_t band(float up, float near);

    std::array<float, 3> sun_{};  // The way to it; the moon is right opposite.
    std::array<float, 3> toward_{};
    std::array<std::uint32_t, std::size_t{2} * kRings * kHighs> bands_{};
    std::array<std::uint32_t, 3> bodies_{};                                                                  // The sun, the moon, and what is dark on that.
    std::vector<std::uint8_t> stars_ = std::vector<std::uint8_t>(std::size_t{24} * kSquares * kSquares, 0);  // How bright one is in each square.
    std::array<std::uint16_t, kFades> fades_{};                                                              // How much is left of 256, by the square of how far it is.
    std::array<std::array<std::array<std::array<std::uint16_t, 3>, kOpen + 1>, 2>, kRimmed + 1> light_{};
    int lamps_ = 0;
};

}  // namespace lucerna
