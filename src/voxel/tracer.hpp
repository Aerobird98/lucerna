// Paints a scene of voxels (scene.hpp) as an eye among them sees it, near and far:
// for every pixel a line goes out until it meets a voxel. That shows in one tone at
// each of its sides, by the same light as in the other picture of it (painter.hpp):
// bright as its cell is, softer shade by blocks, hard shade by voxels.
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

#include "../core/crew.hpp"
#include "painter.hpp"
#include "scene.hpp"
#include "volume.hpp"

namespace lucerna {

class Tracer {
   public:
    // Paints the scene as it is at a tick into a picture of so many pixels. True if it
    // is another than the last.
    bool paint(const Scene &scene, int width, int height, long tick);
    Picture picture() const { return {width_, height_, 0, 0, width_, height_, pixels_.data()}; }

    // (For measuring.)
    struct Times {
        double fill = 0, glow = 0, trace = 0;
        long tones = 0;
    };
    const Times &times() const { return times_; }
    bool tones = true;
    bool plain = false;
    const Volume &volume() const { return volume_; }

   private:
    static constexpr int kFlat = kCellBlocks * kCellBlocks;
    // The layers of blocks that light comes down through, from the lowest ground on.
    static constexpr int kLayers = Volume::kStories * kCellBlocks;

    // A thing that stands in the light of a lamp, and the box in which its shade is.
    struct Before {
        const Volume::Caster *one;
        Box part;
    };
    // How much of the light on each block of a cell a lamp gives to each of the six sides
    // of a voxel, of 256, and, after them, to an edge that looks to it.
    struct Beam {
        const Lamp *lamp;
        std::vector<Before> before;  // What stands in its light there.
        std::array<std::array<std::uint16_t, kFlat>, 7> falls{};
    };
    // The light on a cell.
    struct Glow {
        std::array<std::array<std::uint16_t, 3>, kFlat> light{};  // 256 for a colour as it is.
        std::array<std::uint8_t, kLayers * kFlat> open{};         // 255 where nothing stands about.
        std::array<std::array<std::uint16_t, kFlat>, 6> falls{};  // How much of the light gets to a side, if all lamps do,
        std::vector<Beam> beams;                                  // and what of that is of each.
        std::uint64_t around = 0;                                 // By which piles `open` is as it is.
    };
    struct Lit {
        const Lamp *lamp;
        Field cells;
        std::vector<Before> before;  // All that stands in its light.
    };

    void glow(const Scene &scene);
    void cover(Point cell, Glow &glow) const;
    void shine(const Scene &scene, const std::vector<Lit> &lamps, Point cell, Glow &glow) const;
    std::uint32_t tone(const Volume::Hit &hit) const;
    std::uint32_t lit(const Volume::Hit &hit, const Paint &paint) const;
    bool dark(const Volume::Hit &hit, const Beam &beam, bool above) const;
    std::uint32_t known(const Volume::Hit &hit);
    std::uint32_t seen(const std::array<float, 3> &from, const std::array<float, 3> &way, float least, float most);

    Volume volume_;
    std::vector<Glow> glows_;
    Color dark_;
    int width_ = 0, height_ = 0;
    std::vector<std::uint32_t> pixels_;
    // The tones found already, each with the voxel and the side it is of: as light is the
    // same from wherever it is seen, one voxel is asked about once.
    std::vector<std::atomic<std::uint64_t>> tones_;
    std::uint64_t changes_ = ~std::uint64_t{0};
    Eye eye_;
    Crew crew_;
    Times times_;
};

}  // namespace lucerna
