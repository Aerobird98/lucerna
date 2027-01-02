// Paints a scene of voxels (scene.hpp) as an eye among them sees it, near and far:
// for every pixel a line goes out until it meets a voxel. That shows in one tone at
// each of its sides, by the same light as in the other picture of it (painter.hpp).
// From the face of water (waters.hpp) the line goes on as from a mirror.
//
// As that light is the same from wherever it is seen, the tone of a side is found once, and
// kept until something changes that it goes by (the Dirty Flag pattern, for every cell its own).
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <optional>
#include <vector>

#include "../core/crew.hpp"
#include "air.hpp"
#include "casts.hpp"
#include "painter.hpp"
#include "scene.hpp"
#include "shades.hpp"
#include "tones.hpp"
#include "volume.hpp"
#include "waters.hpp"

namespace lucerna {

class Tracer {
   public:
    // Paints the scene as it is at a tick into a picture of so many pixels. True if it
    // is another than the last.
    bool paint(const Scene &scene, int width, int height, long tick);
    Picture picture() const { return {width_, height_, 0, 0, width_, height_, pixels_.data()}; }

   private:
    static constexpr int kTones = 18;   // So many bits has the place where a tone is kept,
    static constexpr int kColors = 24;  // and so many its colour.
    // The light on a cell, what stands there before each of the lamps that it is of, what the
    // water there keeps of it, and the sum of it all and of what is there and about it.
    struct Glow {
        const Shade *shade = nullptr;
        std::vector<std::vector<Before>> before;
        Keeps keeps{};
        std::uint64_t water = 0;  // The sum of what that goes by.
        std::uint64_t sum = 0;
    };
    struct Sight;
    using Sights = std::array<Sight, Volume::kLines>;       // Along lines side by side,
    using Row = std::array<std::uint32_t, Volume::kLines>;  // and the pixels of these.

    bool glow(const Scene &scene);
    std::uint64_t toward(Point cell) const;
    bool stir(const Scene &scene, long tick);
    std::uint32_t tone(const Volume::Hit &hit, bool raised) const;
    Tone fallen(const Volume::Hit &hit, const Paint &paint, const Tone &own, bool raised) const;
    int over(const Volume::Hit &hit) const;
    Place before(const Volume::Hit &hit, bool above) const;
    bool dark(const Volume::Hit &hit, const Lamp &lamp, const std::vector<Before> &before, bool above) const;
    bool shaded(const Volume::Hit &hit, bool above) const;
    std::uint32_t known(const Volume::Hit &hit, bool raised = false);
    std::uint32_t far(std::uint32_t color, const std::array<float, 3> &from, const Volume::Hit &hit) const;
    void raise(const std::array<float, 3> &from, Sights &sights) const;
    void mirror(const std::array<float, 3> &from, Sights &sights);
    Row seen(const std::array<float, 3> &from, const std::array<Volume::Ways, 3> &ways, float least);

    Volume volume_;
    std::vector<Glow> glows_ = std::vector<Glow>(Volume::kCells);                      // Of every cell, by its slot,
    std::vector<std::uint32_t> ages_ = std::vector<std::uint32_t>(Volume::kCells, 0);  // and which one it is, as they change.
    Shades shades_;
    Color dark_;
    std::optional<double> time_;
    std::optional<Air> air_;  // Over it, where there is a sky.
    // The rings on the water, as they are now, and those that run over each cell, by its slot.
    std::vector<Swell> swells_;
    std::vector<std::vector<const Swell *>> stirs_ = std::vector<std::vector<const Swell *>>(Volume::kCells);
    int width_ = 0, height_ = 0;
    std::vector<std::uint32_t> pixels_;
    // The tones found already, each with the side of the voxel that it is of and the age of the
    // light there.
    std::vector<std::atomic<std::uint64_t>> tones_ = std::vector<std::atomic<std::uint64_t>>(std::size_t{1} << kTones);
    std::uint64_t changes_ = ~std::uint64_t{0};
    Eye eye_;
    Crew crew_;
};

}  // namespace lucerna
