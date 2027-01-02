// What the tests of voxels are made of: a model of any voxels, and a small level of some
// with a picture of it.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "core/cells.hpp"
#include "voxel/model.hpp"
#include "voxel/painter.hpp"
#include "voxel/scene.hpp"

using namespace lucerna;

// The bytes of a .vox file: a model of so many equal frames, `side` by `side`
// voxels wide, all of it of one colour and solid, or else of glass or something
// other. Each voxel is x | y << 8 | z << 16.
inline std::string voxFile(int side, const std::vector<std::uint32_t> &voxels, int frames, bool glass = false, const std::string &color = "\xc8\x64\x32\xff", const std::string &other = "_glass") {
    auto number = [](std::size_t value) {
        std::string bytes;
        for (int i = 0; i < 4; i++) bytes += static_cast<char>(value >> 8 * i & 255);
        return bytes;
    };
    auto word = [&](const std::string &text) { return number(text.size()) + text; };
    const auto wide = static_cast<std::size_t>(side);
    std::string frame = "SIZE" + number(12) + number(0) + number(wide) + number(wide) + number(kMostHigh);
    frame += "XYZI" + number(4 + 4 * voxels.size()) + number(0) + number(voxels.size());
    for (std::uint32_t voxel : voxels) frame += number(voxel | 1U << 24);
    std::string all;
    for (int i = 0; i < frames; i++) all += frame;
    all += "RGBA" + number(1024) + number(0);
    for (int i = 0; i < 256; i++) all += color;
    const std::string kind = number(1) + number(1) + word("_type") + word(other);
    if (glass) all += "MATL" + number(kind.size()) + number(0) + kind;
    return "VOX " + number(150) + "MAIN" + number(0) + number(all.size()) + all;
}

// The pixels of a picture, but for so many at every edge.
inline std::vector<std::uint32_t> inside(const Picture &picture, int margin) {
    const std::vector<std::uint32_t> pixels = picture.pixels();
    std::vector<std::uint32_t> all;
    for (int y = margin; y < picture.height - margin; y++) {
        auto from = pixels.begin() + static_cast<std::ptrdiff_t>(y) * picture.width;
        all.insert(all.end(), from + margin, from + picture.width - margin);
    }
    return all;
}

// All of a scene so many cells on, and so many voxels higher.
inline Scene moved(Scene scene, Point by, int up = 0) {
    auto on = [&]<typename Value>(const Cells<Value> &cells) {
        Cells<Value> all(Area{cells.area().x + by.x, cells.area().y + by.y, cells.width(), cells.height()});
        std::ranges::copy(cells.all(), all.all().begin());
        return all;
    };
    for (Placed &thing : scene.things) std::tie(thing.x, thing.y, thing.z, thing.ground) = std::tuple{thing.x + by.x, thing.y + by.y, thing.z + up, thing.ground + up};
    for (Mark &mark : scene.marks) std::tie(mark.x, mark.y) = std::pair{mark.x + by.x, mark.y + by.y};
    for (Ring &ring : scene.rings) std::tie(ring.x, ring.y) = std::pair{ring.x + by.x, ring.y + by.y};
    for (Lamp &lamp : scene.lamps) lamp = {{lamp.light.at + by, lamp.light.radius, lamp.light.color}, lamp.x + by.x * kCellVoxels, lamp.y + by.y * kCellVoxels, lamp.z + up};
    scene.heights = on(scene.heights);
    for (int &high : scene.heights.all()) high += up;
    scene.light = on(scene.light);
    scene.water = on(scene.water);
    scene.opaque = on(scene.opaque);
    scene.eyeX += by.x;
    scene.eyeY += by.y;
    if (scene.eye) std::tie(scene.eye->x, scene.eye->y, scene.eye->z) = std::tuple{scene.eye->x + by.x * kCellVoxels, scene.eye->y + by.y * kCellVoxels, scene.eye->z + up};
    return scene;
}
// Somewhere on the map for the time `i`, near its middle or as far off as a level can be. (Water is
// never quite even: that comes again after every other cell, both ways together.)
inline Point somewhere(int i) {
    const int far = i % 3 == 0 ? 0 : (1 << 20) - 200;
    return {(i % 2 == 0 ? far : -far) + 33 + i % 7, (i % 4 < 2 ? far : -far) + 99 - i % 7 - i / 2 * 2};
}

// A pool of 5 by 5 cells in a floor of 9 by 9, its middle in the middle of the
// picture, with things about it and rings on it.
struct Pool {
    enum : std::uint8_t { kFloor,
                          kBed,
                          kWater,
                          kHigher,
                          kPost,
                          kPlate,
                          kStain,
                          kTable,
                          kBlock,
                          kHung,
                          kPond,
                          kPuddle,
                          kPane,
                          kWeed };
    static constexpr int kWide = 640;
    static constexpr int kMiddle = 200;
    using Pixels = std::vector<std::uint32_t>;
    Scene scene;
    Painter painter;
    Look look = Look::kLit;  // How the pool and the floor show.

    static constexpr std::uint32_t kRock = 2U << 24;  // From here a box is of rock amid glass.

    // Boxes of voxels: from where along both sides, how wide, and between which heights.
    static Model made(const std::vector<std::array<std::uint32_t, 4>> &boxes, bool glass = false, const std::string &color = "\xc8\x64\x32\xff", const std::string &other = "_glass") {
        std::string error;
        std::vector<std::uint32_t> all;
        for (const auto &[from, side, bottom, top] : boxes) {
            for (std::uint32_t i = side * side * bottom; i < side * side * top; i++) all.push_back((from + i % side) | (from + i / side % side) << 8 | i / side / side << 16);
        }
        return Model::read(voxFile(kCellVoxels, all, 1, glass, color, other), error).value_or(Model::pane());
    }
    Pool() {
        scene.models = {made({{0, 32, 11, 12}}), made({{0, 32, 2, 3}}), made({{0, 32, 10, 11}}, true), made({{0, 32, 16, 17}}, true),
                        made({{14, 4, 0, 24}}), made({{14, 4, 0, 1}}), made({{10, 12, 0, 1}}, false, "\x20\xff\x40\xff"),
                        made({{14, 4, 0, 10}, {10, 12, 10, 12}}), made({{0, 32, 0, 24}}), made({{14, 4, 12, 24}}),
                        made({{kRock, 32, 0, 14}, {0, 32, 16, 17}}, true), made({{0, 32, 12, 13}}, true), made({{0, 4, 28, 30}}, true),
                        made({{14, 4, 0, 8}}, true)};
        scene.water = {9, 9, {0.5F, 0.6F, 0.9F}};
        scene.eyeX = scene.eyeY = 4;
    }

    // The picture with these layers in the pool, dry if that is only its bed.
    Pixels shows(const std::vector<int> &layers, const std::vector<Placed> &things = {}, const std::vector<Ring> &rings = {}, long tick = 0) {
        scene.things = things;
        scene.rings = rings;
        for (int i = 0; i < 81; i++) {
            const Point at{i % 9, i / 9};
            const bool wet = std::abs(at.x - 4) < 3 && std::abs(at.y - 4) < 3;
            for (int layer : wet ? layers : std::vector<int>{kFloor}) scene.things.push_back({layer, at.x, at.y, -12, 0, 0, look});
        }
        scene.changes++;
        return at(tick);
    }
    Pixels at(long tick) {
        painter.paint(scene, kWide, 2 * kMiddle, 2, tick);
        return painter.picture().pixels();
    }
    // The same by a painter that has painted nothing before.
    Pixels anew(long tick) const {
        Painter fresh;
        fresh.paint(scene, kWide, 2 * kMiddle, 2, tick);
        return fresh.picture().pixels();
    }
    // Where two pictures differ: so many pixels right of the middle and under it, row
    // by row.
    static std::vector<Point> other(const Pixels &one, const Pixels &two) {
        std::vector<Point> all;
        for (int i = 0; i < 2 * kMiddle * kWide; i++) {
            if (one[static_cast<std::size_t>(i)] != two[static_cast<std::size_t>(i)]) all.push_back({i % kWide - kWide / 2, i / kWide - kMiddle});
        }
        return all;
    }
    static int red(const Pixels &one, Point at) { return static_cast<int>(one[static_cast<std::size_t>((at.y + kMiddle) * kWide + at.x + kWide / 2)] >> 16 & 255); }
};
