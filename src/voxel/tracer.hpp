// Paints a scene of voxels (scene.hpp) as an eye among them sees it, near and far:
// for every pixel a line goes out until it meets a voxel. That shows in one tone at
// each of its sides, by the same light as in the other picture of it (painter.hpp):
// bright as its cell is, softer shade by blocks, hard shade by voxels.
//
// As that light is the same from wherever it is seen, the tone of a side is found once, and
// kept until something changes that it goes by (the Dirty Flag pattern, for every cell its own).
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

#include "../core/crew.hpp"
#include "painter.hpp"
#include "scene.hpp"
#include "tones.hpp"
#include "volume.hpp"

namespace lucerna {

class Tracer {
   public:
    // Paints the scene as it is at a tick into a picture of so many pixels. True if it
    // is another than the last.
    bool paint(const Scene &scene, int width, int height, long tick);
    Picture picture() const { return {width_, height_, 0, 0, width_, height_, pixels_.data()}; }

   private:
    static constexpr int kFlat = kCellBlocks * kCellBlocks;
    // The layers of blocks that light comes down through, from the lowest ground on.
    static constexpr int kLayers = Volume::kStories * kCellBlocks;
    static constexpr int kTones = 18;  // So many bits has the number of a tone that is kept.
    // How much light falls on a block of a cell, of 256: on each side of a voxel, and, after them,
    // on one at an edge.
    static constexpr std::size_t kEdge = 6;
    using Falls = std::array<std::array<std::uint16_t, kFlat>, kEdge + 1>;

    // What stands in the light of a lamp, and the box in which its shade is.
    struct Before {
        Volume::Caster one;
        Box part;
    };
    // A lamp: which cells its light gets to, all that stands in that, and the key of it.
    struct Lit {
        const Lamp *lamp;
        const Field *cells;
        std::vector<Before> before;
        std::uint64_t key;
    };
    // What a lamp gives of the light on a cell.
    struct Beam {
        double x, y;                 // Where that lamp is,
        std::vector<Before> before;  // and what stands in its light there.
        Falls falls{};
    };
    // The light on a cell.
    struct Glow {
        std::array<std::array<std::uint16_t, 3>, kFlat> light{};  // 256 for a colour as it is.
        std::array<std::uint8_t, kLayers * kFlat> open{};         // 255 where nothing stands about.
        Falls falls{};                                            // How much of it gets there, if all lamps do,
        std::vector<Beam> beams;                                  // and what of that is of each.
        std::uint64_t about = 0;                                  // What is there and about it, by which `open` is as it is,
        std::uint64_t key = 0;                                    // and with that the light, by which all of it is.
    };
    using Row = std::array<std::uint32_t, Volume::kLines>;  // Pixels side by side.
    // What a lamp that hangs on a cell gets to, as long as the same stops it.
    struct View {
        Point at;
        int reach;
        Field cells;
        bool used;
    };

    void glow(const Scene &scene);
    std::vector<Lit> lamps(const Scene &scene);
    void cover(Point cell, Glow &glow) const;
    void shine(const Scene &scene, const std::vector<Lit> &lamps, Point cell, Glow &glow) const;
    std::uint32_t tone(const Volume::Hit &hit) const;
    Tone fallen(const Volume::Hit &hit, const Paint &paint) const;
    bool dark(const Volume::Hit &hit, const Beam &beam, bool above) const;
    std::uint32_t known(const Volume::Hit &hit);
    Row seen(const std::array<float, 3> &from, const std::array<Volume::Ways, 3> &ways, float least);

    Volume volume_;
    std::vector<Glow> glows_ = std::vector<Glow>(Volume::kCells);                    // Of every cell, by its slot,
    std::vector<std::uint8_t> ages_ = std::vector<std::uint8_t>(Volume::kCells, 0);  // and which one it is, as they change.
    std::vector<View> views_;
    Field opaque_{0, 0};
    Color dark_;
    int width_ = 0, height_ = 0;
    std::vector<std::uint32_t> pixels_;
    // The tones found already, each with the side of the voxel it is of, and the age of the
    // light there.
    std::vector<std::atomic<std::uint64_t>> tones_ = std::vector<std::atomic<std::uint64_t>>(std::size_t{1} << kTones);
    std::uint64_t changes_ = ~std::uint64_t{0};
    Eye eye_;
    Crew crew_;
};

}  // namespace lucerna
