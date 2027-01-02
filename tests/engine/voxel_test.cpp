// Models of voxels and the picture painted of them: air, light, shades, mirrors and rings.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "core/cells.hpp"
#include "core/grid.hpp"
#include "script/script.hpp"
#include "test.hpp"
#include "voxel/model.hpp"
#include "voxel/painter.hpp"
#include "voxel/rays.hpp"
#include "voxel/scene.hpp"

using namespace lucerna;

// Air gets into a cell, from the thinnest to the thickest, wherever it does by
// the plainest way: a voxel after another, as long as there is one.
TEST(Air) {
    std::uint32_t dice = 11;
    constexpr int kSide = kCellVoxels;
    for (std::uint32_t thick = 0; thick <= 20; thick++) {
        Rows open(static_cast<std::size_t>(kSide) * (1 + thick % 6), 0);
        for (std::size_t i = 0; i < open.size() * kSide; i++) {
            dice = dice * 1664525 + 1013904223;
            if ((dice >> 8) % 20 >= thick) open[i / kSide] |= 1U << i % kSide;
        }
        Rows air(open.size(), 0);
        auto at = [&](int x, int y, int z) {
            if (z < 0 || z * kSide >= static_cast<int>(air.size())) return false;
            return x < 0 || y < 0 || x >= kSide || y >= kSide || (air[static_cast<std::size_t>(z * kSide + y)] >> x & 1) != 0;
        };
        for (bool more = true; more;) {
            more = false;
            for (int i = 0; i < static_cast<int>(open.size()) * kSide; i++) {
                int x = i % kSide, y = i / kSide % kSide, z = i / kSide / kSide;
                std::uint32_t voxel = 1U << x & open[static_cast<std::size_t>(i / kSide)];
                if (voxel == 0 || at(x, y, z)) continue;
                if (!at(x - 1, y, z) && !at(x + 1, y, z) && !at(x, y - 1, z) && !at(x, y + 1, z) && !at(x, y, z - 1) && !at(x, y, z + 1)) continue;
                air[static_cast<std::size_t>(i / kSide)] |= voxel;
                more = true;
            }
        }
        CHECK(aired(open) == air);
    }
}

// The bytes of a .vox file: a model of so many equal frames, `side` by `side`
// voxels wide, all of it of one colour and solid, or else glass. Each voxel is
// x | y << 8 | z << 16.
static std::string voxFile(int side, const std::vector<std::uint32_t> &voxels, int frames, bool glass = false, const std::string &color = "\xc8\x64\x32\xff") {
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
    const std::string kind = number(1) + number(1) + word("_type") + word("_glass");
    if (glass) all += "MATL" + number(kind.size()) + number(0) + kind;
    return "VOX " + number(150) + "MAIN" + number(0) + number(all.size()) + all;
}

// The pixels of a picture, but for so many at every edge.
static std::vector<std::uint32_t> inside(const Picture &picture, int margin) {
    const std::vector<std::uint32_t> pixels = picture.pixels();
    std::vector<std::uint32_t> all;
    for (int y = margin; y < picture.height - margin; y++) {
        auto from = pixels.begin() + static_cast<std::ptrdiff_t>(y) * picture.width;
        all.insert(all.end(), from + margin, from + picture.width - margin);
    }
    return all;
}

// Models of voxels are read from .vox files, move by their ticks, and are
// painted where the scene has them, in the light that falls there. (The
// model is the one of scripts/voxel.nox: a cube of 4 voxels for one tick,
// then of 8 for three, of the colour 200, 100, 50.)
TEST(Voxels) {
    std::ifstream in(scripts / "cube.vox", std::ios::binary);
    std::stringstream bytes;
    bytes << in.rdbuf();
    std::string error;
    std::optional<Model> cube = Model::read(bytes.str(), error);
    CHECK(cube.has_value());
    if (!cube) return;
    CHECK(cube->moves() && cube->voxels(0).size() == 64 && cube->voxels(1).size() == 512);
    CHECK(cube->frameAt(0) == 0 && cube->frameAt(1) == 1 && cube->frameAt(3) == 1 && cube->frameAt(4) == 0 && cube->frameAt(-1) == 1);
    // A file cut anywhere, or of something else, is refused or read, and never harms.
    CHECK(!Model::read("", error) && !Model::read("not a model", error) && !error.empty());
    for (std::size_t size = 0; size < bytes.str().size(); size += 7) Model::read(std::string_view(bytes.str()).substr(0, size), error);
    // It has at most kMostFrames frames.
    CHECK(Model::read(voxFile(1, {0}, kMostFrames), error).has_value() && !Model::read(voxFile(1, {0}, kMostFrames + 1), error));

    Scene scene;
    scene.models.push_back(*cube);
    // (As deep as a ground is, it does not stand out: see the end.)
    scene.things.push_back({0, 2, 3, -12, 0, 0, Look::kLit, -1});
    scene.width = 20;
    scene.height = 10;
    scene.eyeX = 2;
    scene.eyeY = 3;
    scene.changes = 1;
    Painter painter;
    CHECK(painter.paint(scene, 160, 80, 1, 0));
    CHECK(painter.picture().width == 160 && painter.picture().pixels().size() == 160 * 80);
    // Every pixel is of a voxel, brightest on the top, or of nothing: a cube
    // of 4 has 4 by 4 tops and as many of each side, and no gaps.
    auto painted = [&] {
        std::map<std::uint32_t, int> count;
        for (std::uint32_t pixel : painter.picture().pixels()) count[pixel]++;
        count.erase(0);
        return count;
    };
    std::map<std::uint32_t, int> small = painted();
    CHECK(small.size() == 3 && small.count(0xffc86432) == 1);
    int pixels = 0;
    for (const auto &[color, count] : small) pixels += count;
    CHECK(pixels >= 48 && pixels <= 56);
    // It is painted again only when something is other than it was.
    CHECK(!painter.paint(scene, 160, 80, 1, 0) && !painter.paint(scene, 160, 80, 1, 4));
    CHECK(painter.paint(scene, 160, 80, 1, 1));
    CHECK(painted() != small);
    CHECK(cellSide(1280, 544, 160, 68, 8) == 8 && cellSide(1280, 544, 60, 34, 8) == 16 && cellSide(10, 10, 60, 34, 8) == 8);
    {
        // However many models have shown since, it looks as it did.
        Scene many = scene;
        Painter other;
        for (int i = 1; i <= 1100; i++) {
            many.models.push_back(*cube);
            many.things[0].model = i % 1100;
            many.changes++;
            other.paint(many, 160, 80, 1, 0);
        }
        CHECK(!painter.paint(scene, 160, 80, 1, 1) && painter.paint(scene, 160, 80, 1, 0) && other.picture().pixels() == painter.picture().pixels());
        painter.paint(scene, 160, 80, 1, 1);
    }
    // Held at a tick of its round, it stays there.
    scene.things[0].still = 0;
    scene.changes++;
    CHECK(cube->round() == 4 && painter.paint(scene, 160, 80, 1, 1) && painted() == small);
    CHECK(!painter.paint(scene, 160, 80, 1, 2));
    scene.things[0].still = -1;
    scene.changes++;
    scene.marks.push_back({2, 3, *Color::parse("#00ff00")});
    CHECK(painter.paint(scene, 160, 80, 1, 0));
    // A memory is dim with a hint of its hue, whatever the light; a thing in no light is black.
    scene.marks.clear();
    scene.things[0].look = Look::kMemory;
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted().count(0xffc86432) == 0);
    std::map<std::uint32_t, int> memory = painted();
    for (const auto &[color, count] : memory) CHECK(((color >> 16) & 255) < 100 && ((color >> 16) & 255) > (color & 255));
    CHECK(!painter.paint(scene, 160, 80, 1, 1));  // And it stands still.
    scene.light = {6, 6};
    scene.changes++;
    CHECK(!painter.paint(scene, 160, 80, 1, 0) && painted() == memory);
    // It has the hue of the dark.
    auto green = [&] {
        int all = 0;
        for (const auto &[color, count] : painted()) all += ((color >> 8) & 255) > (color & 255) + 16;
        return all;
    };
    CHECK(memory.size() == 3 && green() == 0);
    scene.dark = {150, 188, 138};
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted().size() == 3 && green() == 3);
    scene.dark = Scene{}.dark;
    scene.things[0].look = Look::kLit;
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted().size() == 1 && painted().count(0xff000000) == 1);
    // Beside its cell it is the same, elsewhere; struck, it blazes in any light.
    scene.light = {0, 0};
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted() == small);
    std::vector<std::uint32_t> before = painter.picture().pixels();
    scene.things[0].dx = 4;
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted() == small);
    std::size_t moved = 0;
    for (std::size_t i = 0; i < before.size(); i++) moved += before[i] != 0 && painter.picture().pixels()[i + 2 * 160 + 4] == before[i];
    CHECK(static_cast<int>(moved) == pixels);
    scene.things[0].dx = 0;
    scene.things[0].look = Look::kStruck;
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted().size() == 3 && painted().count(0xffc86432) == 0);
    // Tinted, it takes the hue and keeps how bright it is.
    scene.things[0].look = Look::kLit;
    scene.things[0].tint = Color{0, 0, 255};
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted().size() == 3 && painted().count(0xffc86432) == 0);
    bool blue = true;
    for (const auto &[color, count] : painted()) blue = blue && (color & 0xff) > (color >> 16 & 0xff);
    CHECK(blue);
    scene.things[0].tint.reset();
    // A stain colours what is highest, and leaves the sides under it.
    std::string dyed = bytes.str();
    std::size_t paint = dyed.find("\xc8\x64\x32");
    CHECK(paint != std::string::npos);
    if (paint == std::string::npos) return;
    dyed.replace(paint, 3, {0, 0, '\xc8'});
    std::optional<Model> dye = Model::read(dyed, error);
    CHECK(dye.has_value());
    if (!dye) return;
    scene.models.push_back(*dye);
    scene.things[0].stain = 1;
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0) && painted()[0xff0000c8] == small[0xffc86432] && painted().count(0xffc86432) == 0);
    CHECK(painted().size() == 5);
    // What is nearer hides what is behind it.
    scene.things = {{0, 2, 3, -12, 0, 0, Look::kLit, -1}, {0, 2, 3, -12, 2, 0, Look::kLit, -1}};
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 2, 0) && painted().count(0xffc86432) == 1);
    // Turned by 4 more it is the mirror image, left and right changed, of what
    // is turned as far the other way (but for the pixels along an edge).
    std::optional<Model> bent = Model::read(voxFile(kCellVoxels, {0, 1, 2, 2 | 1 << 8, 9 | 4 << 8}, 1), error);
    CHECK(bent.has_value());
    if (!bent) return;
    scene.models.push_back(*bent);
    auto drawn = [&](int turn) {
        scene.things = {{2, 2, 3, -12, turn, 0, Look::kLit, -1}};
        scene.changes++;
        painter.paint(scene, 160, 80, 1, 0);
        return painter.picture().pixels();
    };
    auto mirrors = [](const std::vector<std::uint32_t> &one, const std::vector<std::uint32_t> &other) {
        for (std::size_t i = 0; i < one.size(); i++) {
            std::size_t across = i + 159 - 2 * (i % 160);
            if (one[i] != 0 && other[across - 1] == 0 && other[across] == 0 && other[across + 1] == 0) return false;
        }
        return true;
    };
    for (int turn = 0; turn < 4; turn++) {
        std::vector<std::uint32_t> image = drawn(4 + turn);
        std::vector<std::uint32_t> back = drawn((4 - turn) % 4);
        CHECK(mirrors(image, back) && mirrors(back, image) && !mirrors(image, image));
    }
    {
        // Some quarters of a model and the rest of it look as all of it does, turned
        // any way, and what lies before it is as much in shade: they are as solid,
        // though its file holds its faces alone.
        auto box = [&](std::uint32_t high) {
            std::vector<std::uint32_t> faces;
            for (std::uint32_t z = 0; z < high; z++) {
                for (std::uint32_t y = 2; y < 30; y++) {
                    for (std::uint32_t x = 4; x < 32; x++) {
                        if (x == 4 || x == 31 || y == 2 || y == 29 || z == 0 || z == high - 1) faces.push_back(x | y << 8 | z << 16);
                    }
                }
            }
            return Model::read(voxFile(kCellVoxels, faces, 1), error).value_or(Model::pane());
        };
        const Model wall = box(40);
        Scene parted = scene;
        parted.models = {box(12), wall, wall.part(quarters(1)), wall.part(quarters(6)), wall.part(quarters(14)).part(quarters(8))};
        Painter other;
        auto made = [&](const std::vector<int> &parts, int turn) {
            parted.things = {{0, 3, 3, -12, 0, 0, Look::kLit, -1}, {0, 2, 4, -12, 0, 0, Look::kLit, -1}};
            for (int part : parts) parted.things.push_back({part, 2, 3, -12, turn, 0, Look::kLit, -1});
            parted.changes++;
            other.paint(parted, 160, 80, 1, 0);
            return other.picture().pixels();
        };
        for (int turn = 0; turn < 8; turn++) CHECK(made({1}, turn) == made({2, 3, 4}, turn) && made({1}, turn) != made({2, 3}, turn));
        // What of a model lies where a part of another has a voxel, whichever way
        // that is turned, is told voxel by voxel.
        for (int turn = 0; turn < 8; turn++) {
            const Model part = wall.part(quarters(1));
            const Model fitted = wall.part(part.places(turn));
            std::set<std::array<int, 3>> there;
            for (const Voxel &voxel : wall.voxels(0)) {
                const Voxel at = turned(voxel, turn);
                if (voxel.x >= 16 && voxel.y >= 16) there.insert({at.x, at.y, at.z});
            }
            for (const Voxel &voxel : wall.voxels(0)) CHECK(fitted.holds(voxel) == there.contains({voxel.x, voxel.y, voxel.z}));
        }
        // What stands on another is as it was but for its height: in one of its frames
        // it touches that, and in none it is in it, whichever way that is turned. Of a
        // part only what there is of it counts, and what would be too high is left out.
        auto voxels = [&](const std::vector<std::array<std::uint32_t, 3>> &all) {
            std::vector<std::uint32_t> found;
            for (const auto &[x, y, z] : all) found.push_back(x | y << 8 | z << 16);
            return Model::read(voxFile(kCellVoxels, found, 1), error).value_or(Model::pane());
        };
        auto held = [](const Model &model) {
            std::vector<Voxel> all;
            for (int tick = 0; tick < model.round(); tick++) {
                for (const Voxel &voxel : model.voxels(model.frameAt(tick))) {
                    if (model.holds(voxel)) all.push_back(voxel);
                }
            }
            return all;
        };
        // (Of the cube the second frame alone comes to where some of these are.)
        const Model rough = voxels({{1, 1, 3}, {6, 2, 9}, {30, 1, 5}, {25, 3, 12}, {30, 30, 2}, {26, 29, 7}, {2, 30, 20}, {6, 25, 1}, {20, 20, 30}});
        const Model legs = voxels({{3, 3, 0}, {20, 20, 10}, {21, 20, 11}});
        const Model moving = Model::read(bytes.str(), error).value_or(Model::pane());
        const std::vector<Model> things{moving, legs, legs.part(quarters(1)), legs.part(legs.places(0)), legs.part(quarters(1)).atop(rough, 1), wall};
        for (int i = 0; i < 16 * static_cast<int>(things.size()); i++) {
            const Model &thing = things[static_cast<std::size_t>(i / 16)];
            const Model under = i / 8 % 2 == 0 ? rough : rough.part(quarters(5));
            std::map<std::pair<int, int>, int> high;
            for (const Voxel &voxel : under.voxels(0)) {
                const Voxel at = turned(voxel, i % 8);
                if (under.holds(voxel)) high[{at.x, at.y}] = at.z + 1;
            }
            const std::vector<Voxel> was = held(thing);
            const std::vector<Voxel> now = held(thing.atop(under, i % 8));
            int up = -kMostHigh;
            for (const Voxel &voxel : was) up = std::max(up, high[{voxel.x, voxel.y}] - voxel.z);
            std::vector<Voxel> right;
            for (Voxel voxel : was) {
                if (voxel.z + up >= kMostHigh) continue;
                voxel.z = static_cast<std::uint8_t>(voxel.z + up);
                right.push_back(voxel);
            }
            CHECK(std::equal(now.begin(), now.end(), right.begin(), right.end(), [](const Voxel &one, const Voxel &other) {
                return one.x == other.x && one.y == other.y && one.z == other.z && one.color == other.color;
            }));
        }
        CHECK(held(wall.atop(rough, 0)).size() < held(wall).size() && held(legs.atop(rough, 0)).size() == 3);
        // And each is seen where it is.
        parted.things = {{2, 2, 3, -12}, {3, 2, 3, -12}, {4, 2, 3, -12}};
        std::map<int, int> shows;
        for (int cell = 0; cell < 200; cell++) {
            for (int which : parted.seen(cell % 20, cell / 20)) shows[which]++;
        }
        CHECK(shows.size() == 3);
        // What is turned is painted again, whichever of its frames shows.
        parted.models = {Model::read(voxFile(kCellVoxels, {0, 9, 31, 31 << 8, 31 | 31 << 8}, 5), error).value_or(Model::pane())};
        for (int frame : {4, 0}) {
            parted.things = {{0, 2, 3, -12, frame == 0 ? 1 : 0, 0, Look::kFelt, frame}};
            parted.changes++;
            CHECK(other.paint(parted, 160, 80, 1, 0));
        }
    }
    // What stands on the ground stands out: the edge of its top is lit, and a
    // dark film is around it that hides none of it.
    scene.things = {{0, 2, 3, 0, 0, 0, Look::kLit, -1}};
    scene.changes++;
    CHECK(painter.paint(scene, 160, 80, 1, 0));
    std::map<std::uint32_t, int> standing = painted();
    CHECK(standing[0xffff964b] > 0 && standing[0xffc86432] + standing[0xffff964b] == small[0xffc86432]);
    int film = standing[0xff050509];
    int own = 0;
    for (const auto &[color, count] : standing) own += count;
    CHECK(film > 16 && own == pixels + film);

    // Midway between two cells it is as much beside the one as the other, and
    // stands in the light of there and shades the ground there.
    std::vector<std::uint32_t> all;
    for (std::uint32_t i = 0; i < kCellVoxels * kCellVoxels; i++) all.push_back(i % kCellVoxels | i / kCellVoxels << 8);
    std::optional<Model> ground = Model::read(voxFile(kCellVoxels, all, 1), error);
    CHECK(ground.has_value());
    if (!ground) return;
    scene.models.push_back(*ground);
    scene.light = {6, 6};
    for (int i = 0; i < 36; i++) scene.light.at(i % 6, i / 6) = {0.1F * static_cast<float>(i % 6), 0.5F, 1.0F};
    auto beside = [&](int x, int dx, int z) {
        scene.things = {{3, 2, 3, -12}, {3, 3, 3, -12}, {0, x, 3, z}};
        scene.things[2].dx = dx;
        scene.changes++;
        painter.paint(scene, 160, 80, 1, 1);
        return painter.picture().pixels();
    };
    CHECK(beside(2, 16, 0) == beside(3, -16, 0) && beside(2, 16, 0) != beside(2, 12, 0));
    scene.light = {0, 0};
    // What stands behind the ground shades it, as much wherever in its block of
    // voxels it is, and as much when it is hollow; glass does not.
    std::vector<std::uint32_t> bare;
    auto shaded = [&](const std::optional<Model> &model, int z = -12) {
        scene.things = {{3, 2, 3, -12}};
        if (model) {
            scene.models.push_back(*model);
            scene.things.push_back({4, 1, 3, z});
        }
        scene.set++;
        scene.changes++;
        painter.paint(scene, 160, 80, 1, 0);
        scene.models.resize(4);
        std::vector<std::uint32_t> pixels = painter.picture().pixels();
        for (std::size_t i = 0; i < bare.size(); i++) pixels[i] = bare[i] == 0 ? 0 : pixels[i];
        return pixels;
    };
    bare = shaded(std::nullopt);
    auto wall = [&](std::uint32_t from, std::uint32_t to, bool full) {
        std::vector<std::uint32_t> voxels;
        for (std::uint32_t i = 0; i < 24 * kCellVoxels * kCellVoxels; i++) {
            std::uint32_t x = i % kCellVoxels, y = i / kCellVoxels % kCellVoxels, z = i / kCellVoxels / kCellVoxels;
            bool inside = x > from && x < to && y > 0 && y < kCellVoxels - 1 && z > 0 && z < 23;
            if (x >= from && x <= to && (full || !inside)) voxels.push_back(x | y << 8 | z << 16);
        }
        return Model::read(voxFile(kCellVoxels, voxels, 1), error);
    };
    std::vector<std::uint32_t> thin = shaded(wall(28, 28, true));
    CHECK(thin != bare && thin == shaded(wall(29, 29, true)) && thin == shaded(wall(31, 31, true)));
    CHECK(shaded(wall(20, 31, true)) == shaded(wall(20, 31, false)) && shaded(wall(20, 31, true)) != thin);
    CHECK(shaded(Model::pane(), 0) == bare);
    // A mark shows on the ground of its cell, or on dark glass where there is
    // none; what is far below shows through that in its own colour.
    auto marked = [&](std::vector<Placed> things) {
        scene.things = std::move(things);
        scene.marks = {{2, 3, *Color::parse("#00ff00")}};
        scene.changes++;
        painter.paint(scene, 160, 80, 1, 0);
        scene.marks.clear();
        return painted();
    };
    CHECK(marked({{3, 2, 3, -1}})[0xff64a519] > 900 && marked({})[0xff024103] > 1000);
    CHECK(marked({{0, 2, 3, -30}})[0xff5c6e19] == small[0xffc86432]);
    // Water, which is glass in the ground, lets as much of each colour through
    // as is said of its cell, all of it where nothing is, and the less the
    // deeper it is; from one cell to the next that changes by and by.
    scene.models.push_back(Model::pane());
    auto sunken = [&](int deep, int z) {
        scene.things = {{3, 2, 3, z - deep}, {3, 3, 3, z - deep}, {4, 2, 3, z}, {4, 3, 3, z}};
        scene.changes++;
        painter.paint(scene, 160, 80, 1, 0);
        return painted();
    };
    auto most = [&](int deep, int z) {
        std::map<std::uint32_t, int> count = sunken(deep, z);
        std::uint32_t color = std::max_element(count.begin(), count.end(), [](const auto &one, const auto &other) { return one.second < other.second; })->first;
        return std::array<int, 3>{static_cast<int>(color >> 16 & 255), static_cast<int>(color >> 8 & 255), static_cast<int>(color & 255)};
    };
    const std::array<int, 3> bright = most(2, -12);
    const std::array<int, 3> above = most(2, -8);
    const std::size_t shades = sunken(2, -12).size();
    CHECK(most(8, -12)[0] < bright[0]);
    scene.water = {6, 6, {1, 0.5F, 0.25F}};
    const std::array<int, 3> tinted = most(2, -12);
    CHECK(tinted[0] == bright[0] && tinted[1] < bright[1] * 3 / 4 && tinted[2] < tinted[1] && sunken(2, -12).size() == shades && most(2, -8) == above);
    for (int y = 0; y < 6; y++) scene.water.at(2, y) = {1, 1, 1};
    CHECK(sunken(2, -12).size() > shades + kCellBlocks / 2);
    // Sight ends softly: beside a cell that is only remembered the ground goes
    // over into that by steps, from its middle on; what stands on it does not.
    auto lit = [&](int z, bool more) {
        scene.things = {{3, 2, 3, z}};
        if (more) scene.things.push_back({3, 3, 3, -12, 0, 0, Look::kMemory});
        scene.changes++;
        painter.paint(scene, 160, 80, 1, 0);
        return painted();
    };
    const int whole = lit(-12, false)[0xffc86432];
    std::map<std::uint32_t, int> soft = lit(-12, true);
    CHECK(whole > 900 && soft[0xffc86432] > whole * 2 / 5 && soft[0xffc86432] < whole * 3 / 5);
    std::vector<int> steps;  // (Of red, from the memory on.)
    for (const auto &[color, count] : soft) {
        if (count > 100) steps.push_back(static_cast<int>(color >> 16 & 255));
    }
    CHECK(steps.size() == 2 + kCellBlocks / 2 && steps[1] - steps[0] < (steps.back() - steps[0]) / 4);
    CHECK(lit(0, true)[0xffc86432] == lit(0, false)[0xffc86432]);

    // Painted by the patches that changed, a picture is the one painted anew of
    // the same level somewhere else; also for one who is told only what was
    // painted. In the end there is one thing, larger than the small picture.
    std::uint32_t dice = 7;
    auto roll = [&](std::uint32_t sides) {
        dice = dice * 1664525 + 1013904223;
        return static_cast<int>((dice >> 8) % sides);
    };
    // (Far from the edges of the light, which are where the level's are.)
    scene.things = {{3, 10, 11, -12}, {4, 9, 10, -12}, {4, 10, 10, -12}, {3, 11, 11, -12}, {3, 10, 12, -12}, {3, 11, 12, -12}};
    for (int i = 0; i < 40; i++) scene.things.push_back({0, roll(8) + 6, roll(8) + 7, roll(9) - 4, roll(8), roll(4), static_cast<Look>(roll(4)), -1});
    scene.light = {60, 40, {0.5F, 0.7F, 1.0F}};
    scene.water = {60, 40, {0.9F, 0.4F, 0.6F}};
    std::vector<std::uint32_t> told;
    for (int step = 0; step < 160; step++) {
        if (step == 80) scene.things.resize(1);
        Placed &one = scene.things[static_cast<std::size_t>(roll(static_cast<std::uint32_t>(scene.things.size())))];
        scene.marks.clear();
        if (roll(4) == 0) scene.marks.push_back({roll(6) + 8, roll(6) + 8, *Color::parse("#00ff00")});
        if (roll(4) == 0) one.dx = roll(32) - 16;
        if (roll(4) == 0) one.x = roll(8) + 6;
        if (roll(4) == 0) one.stain = roll(3) - 1;
        if (one.z <= -12) one.look = static_cast<Look>(roll(2));
        if (roll(4) == 0) scene.light.at(roll(6) + 8, roll(6) + 8) = {1.0F, 0.2F, 0.1F};
        if (roll(4) == 0) scene.water.at(roll(6) + 8, roll(6) + 8) = {0.3F, 0.8F, 1.0F};
        if (roll(4) == 0) scene.rings = {{8 + roll(24) / 8.0, 9 + roll(24) / 8.0, (1 + roll(4)) / 4.0, roll(40), 0}, {10, 10, 1, roll(9), 9 + roll(9)}};
        if (roll(2) == 0) scene.eyeX = one.x + roll(32) / 16.0 - 1;
        if (roll(2) == 0) scene.eyeY = one.y + roll(32) / 16.0 - 1;
        scene.changes++;
        int wide = step % 20 < 10 ? 170 : 40;
        int scale = step % 20 < 5 ? 1 : 3;
        std::vector<std::uint32_t> last = painter.picture().pixels();
        bool another = painter.paint(scene, wide, 90, scale, step / 4);
        Picture picture = painter.picture();
        Scene on = scene;
        auto move = [](auto &x, auto &y) { x += 30, y += 10; };
        move(on.eyeX, on.eyeY);
        for (int y = 0; y < 30; y++) {
            for (int x = 0; x < 30; x++) {
                on.light.at(x + 30, y + 10) = scene.light.at(x, y);
                on.water.at(x + 30, y + 10) = scene.water.at(x, y);
            }
        }
        for (Placed &thing : on.things) move(thing.x, thing.y);
        for (Mark &mark : on.marks) move(mark.x, mark.y);
        for (Ring &ring : on.rings) move(ring.x, ring.y);
        Painter fresh;
        fresh.paint(on, wide, 90, scale, step / 4);
        CHECK(picture.pixels() == fresh.picture().pixels() && (another || picture.pixels() == last));
        CHECK(fresh.painted().size() == 1);
        std::vector<std::uint32_t> canvas(picture.canvas, picture.canvas + static_cast<std::ptrdiff_t>(picture.wide) * picture.high);
        told.resize(canvas.size());
        for (const Part &part : painter.painted()) {
            for (int y = part.y; y < part.y + part.height; y++) {
                auto from = static_cast<std::ptrdiff_t>(y) * picture.wide + part.x;
                std::copy_n(canvas.begin() + from, part.width, told.begin() + from);
            }
        }
        CHECK(told == canvas);
    }
    scene.eyeX = 2;
    scene.eyeY = 3;

    // Every cell of the level in the picture is found again from where it shows,
    // and reaches into it.
    int found = 0;
    for (int y = -4; y < 10; y++) {
        for (int x = -4; x < 10; x++) {
            std::optional<Point> at = scene.shown(x, y);
            if (!at) continue;
            found++;
            CHECK(scene.reaches({x, y}));
            CHECK((scene.under(at->x, at->y) == Point{x, y}));
        }
    }
    CHECK(found > 20 && !scene.reaches({200, 0}) && !scene.shown(200, 0) && !scene.under(20, 0));

    // What shows in a cell of the grid is what the picture there is not the same
    // without, first that of which the most does. (There can be the shade at the
    // rims of a thing too, where nothing else is.) Glass is seen through.
    scene.light = {0, 0};
    std::vector<std::uint32_t> tall;
    for (std::uint32_t i = 0; i < 40 * 16; i++) tall.push_back(i % 4 | (i / 4 % 4) << 8 | (i / 16) << 16);
    std::optional<Model> post = Model::read(voxFile(kCellVoxels, tall, 1), error);
    CHECK(post.has_value());
    if (!post) return;
    scene.models.push_back(*post);
    int several = 0;
    for (int scale : {1, 2}) {
        scene.zoom = 8 * scale;
        scene.things = {{3, 2, 3, -12}, {3, 1, 3, -12}, {4, 2, 3, 1}, {0, 2, 3, 0, 1}, {1, 2, 3, 9, 5, 0, Look::kLit, 0, 3, -4}, {2, 3, 2, 0, 6}, {1, 1, 2, 14}, {5, 2, 3, 0}};
        scene.changes++;
        painter.paint(scene, 160, 80, scale, 0);
        const std::vector<std::uint32_t> whole = painter.picture().pixels();
        std::vector<std::vector<std::uint32_t>> without;
        for (std::size_t i = 0; i < scene.things.size(); i++) {
            Scene less = scene;
            less.things.erase(less.things.begin() + static_cast<std::ptrdiff_t>(i));
            Painter fresh;
            fresh.paint(less, 160, 80, scale, 0);
            without.push_back(fresh.picture().pixels());
        }
        for (int cell = 0; cell < 200; cell++) {
            const std::vector<int> seen = scene.seen(cell % 20, cell / 20);
            several += seen.size() > 1;
            std::vector<int> lacks;
            for (int i = 0; i < static_cast<int>(without.size()); i++) {
                const std::vector<std::uint32_t> &less = without[static_cast<std::size_t>(i)];
                int other = 0;
                int alone = 0;
                for (int dot = 0; dot < 64; dot++) {
                    auto at = static_cast<std::size_t>((cell / 20 * 8 + dot / 8) * 160 + cell % 20 * 8 + dot % 8);
                    other += whole[at] != less[at];
                    alone += whole[at] != less[at] && less[at] == 0;
                }
                bool shows = std::count(seen.begin(), seen.end(), i) == 1;
                CHECK(shows ? other > 0 && i != 2 : alone <= 16 * scale || i == 2);
                lacks.push_back(other);
            }
            // (A ground is not the same either where only its shade is another.)
            for (std::size_t i = 1; i < seen.size(); i++) {
                if (seen[i] > 2) CHECK(lacks[static_cast<std::size_t>(seen[i - 1])] + 8 * scale >= lacks[static_cast<std::size_t>(seen[i])]);
            }
        }
    }
    CHECK(several > 10 && scene.seen(20, 0).empty() && scene.seen(-1, 3).empty());
    // What is nearer hides what is behind it, whichever was put first.
    Point middle = *scene.shown(2, 3);
    for (int upper : {0, 1}) {
        scene.things = {{3, 2, 3, -12}, {3, 2, 3, -12}};
        scene.things[static_cast<std::size_t>(upper)].z = -4;
        CHECK(scene.seen(middle.x, middle.y) == std::vector<int>{upper});
    }

    // Whatever stands about an edge of the picture, high up or beside its cell,
    // what shows of it is what a wider picture shows there. (Seen from here, the
    // canvas goes on as far as it can beyond the picture.)
    scene.zoom = 8;
    scene.eyeY = 3.5;
    auto framed = [&](int margin) {
        scene.width = 20 + 2 * margin;
        scene.height = 10 + 2 * margin;
        painter.paint(scene, scene.width * 8, scene.height * 8, 1, 0);
        return inside(painter.picture(), margin * 8);
    };
    for (int i = 0; i < 4 * 17 * 17; i++) {
        int beside = i % 4 < 3 ? (i % 4 - 1) * kCellVoxels : 0;
        scene.things = {{3, i / 4 % 17 - 6, i / 68 - 5, i % 4 < 3 ? 0 : kMostHigh}};
        scene.things[0].dx = beside;
        scene.things[0].dy = -beside;
        scene.changes++;
        CHECK(framed(0) == framed(4));
    }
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
    static Model made(const std::vector<std::array<std::uint32_t, 4>> &boxes, bool glass = false, const std::string &color = "\xc8\x64\x32\xff") {
        std::string error;
        std::vector<std::uint32_t> all;
        for (const auto &[from, side, bottom, top] : boxes) {
            for (std::uint32_t i = side * side * bottom; i < side * side * top; i++) all.push_back((from + i % side) | (from + i / side % side) << 8 | i / side / side << 16);
        }
        return Model::read(voxFile(kCellVoxels, all, 1, glass, color), error).value_or(Model::pane());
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

// The ground is as high as what is firm there: under whoever stands on a cell, and
// step by step under one on its way to another.
TEST(Ground) {
    std::string error;
    // All of a cell at a height, from x on.
    auto slab = [&](int z, int from, bool glass = false) {
        std::vector<std::uint32_t> voxels;
        for (int i = 0; i < kCellVoxels * kCellVoxels; i++) {
            const auto x = static_cast<std::uint32_t>(i % kCellVoxels), y = static_cast<std::uint32_t>(i / kCellVoxels);
            if (i % kCellVoxels >= from) voxels.push_back(x | y << 8 | static_cast<std::uint32_t>(z) << 16);
        }
        Model model = *Model::read(voxFile(kCellVoxels, voxels, 1, glass), error);
        model.firm = true;
        return model;
    };
    Scene scene;
    scene.models = {slab(11, 0), slab(6, 0), slab(10, 0, true), slab(15, 20), slab(20, 0)};
    enum { kFloor,
           kBed,
           kWater,
           kStep,
           kGrass };
    scene.models[kGrass].firm = false;
    auto lay = [&](const std::vector<Placed> &all) {
        scene.piles = {7, 7};
        for (const Placed &thing : all) scene.piles.at({thing.x, thing.y}).push_back(thing);
    };
    lay({});
    CHECK(scene.ground({4, 4}, {0, 0}) == 0);
    lay({{kFloor, 4, 4, -12}, {kGrass, 4, 4, -12}, {kBed, 5, 4, -12}, {kWater, 5, 4, -12}, {kFloor, 4, 5, -12}, {kStep, 4, 5, -12}});
    // One is on the floor and not on the grass, and on the bed of the water and not
    // on its face; with nothing firm there it is as on a floor.
    CHECK(scene.ground({4, 4}, {0, 0}) == 0 && scene.ground({5, 4}, {0, 0}) == -5 && scene.ground({6, 4}, {0, 0}) == 0);
    // As long as a quarter of a foot of 8 voxels is on the floor it is up there.
    CHECK(scene.ground({4, 4}, {18, 0}) == 0 && scene.ground({4, 4}, {19, 0}) == -5);
    CHECK(scene.ground({5, 4}, {-14, 0}) == 0 && scene.ground({5, 4}, {-13, 0}) == -5);
    // So it is on a step, however that is turned, or as in a mirror.
    for (int turn = 0; turn < 8; turn++) {
        scene.piles.at({4, 5}).back().turn = turn;
        const std::array<Point, 4> ways{{{1, 0}, {0, 1}, {-1, 0}, {0, -1}}};
        const Point way = ways[static_cast<std::size_t>(turn < 4 ? turn : (turn + 1) % 4)];
        CHECK(scene.ground({4, 5}, {way.x * 2, way.y * 2}) == 4 && scene.ground({4, 5}, {way.x, way.y}) == 0);
        CHECK(scene.ground({4, 5}, {-way.x * 12, -way.y * 12}) == 0);
    }
    // What lies higher is the ground, whatever is under it, and a part is only where it
    // is. (What is but put there is none.)
    lay({{kFloor, 4, 4, 3}, {kFloor, 4, 4, -12}});
    scene.put = {{kFloor, 4, 4, 9}};
    CHECK(scene.ground({4, 4}, {0, 0}) == 15 && scene.ground({6, 6}, {0, 0}) == 0 && scene.ground({7, 7}, {0, 0}) == 0);
    scene.models.push_back(scene.models[kFloor].part(quarters(1)));
    lay({{5, 4, 4}});
    CHECK(scene.ground({4, 4}, {0, 0}) == 12 && scene.ground({4, 4}, {-3, -3}) == 0);
}

// All that can be in the picture is gathered: first what lies on the cells in reach, row by
// row and as it lies there, then what was put. What lies out of sight is a memory, and makes
// no rings.
TEST(Gathered) {
    std::string error;
    Scene scene;
    scene.models = {*Model::read(voxFile(1, {0}, 1), error), *Model::read(voxFile(1, {0}, 3), error)};
    scene.width = 12;
    scene.height = 6;
    scene.piles = {60, 50};
    for (Point at : scene.piles.area()) scene.piles.at(at) = {{0, at.x, at.y, -12}, {1, at.x, at.y, 2, 5, at.x}};
    scene.piles.at({1, 1}).clear();
    scene.piles.at({2, 1}).back().rings = 0.5;
    scene.piles.at({0, 2}).back().rings = 0.75;
    scene.put = {{1, 40, 40}, {0, 1, 1}};
    scene.stirred = {{3, 4, 1}};
    // All of them, each with its place, and the rings with theirs.
    using Row = std::vector<double>;
    auto gathered = [&](int changes) {
        scene.changes += static_cast<std::uint64_t>(changes);
        scene.gather();
        std::vector<Row> all;
        for (const Placed &thing : scene.things) all.push_back({1.0 * thing.model, 1.0 * thing.x, 1.0 * thing.y, 1.0 * thing.z, thing.look == Look::kMemory ? 1.0 : 0.0});
        for (const Ring &ring : scene.rings) all.push_back({ring.x, ring.y, ring.strength, static_cast<double>(ring.late), static_cast<double>(ring.every)});
        CHECK(scene.lying > 20 && scene.lying + scene.put.size() == scene.things.size());
        return all;
    };
    auto should = [&](const std::function<bool(Point)> &seen) {
        std::vector<Row> all, rings;
        for (Point at : scene.piles.area()) {
            if (!scene.reaches(at)) continue;
            for (const Placed &thing : scene.piles.at(at)) {
                all.push_back({1.0 * thing.model, 1.0 * at.x, 1.0 * at.y, 1.0 * thing.z, seen(at) ? 0.0 : 1.0});
                if (thing.rings > 0 && seen(at)) rings.push_back({1.0 * at.x, 1.0 * at.y, thing.rings, 1.0 * at.x, 1.0 * scene.models[1].round()});
            }
        }
        all.insert(all.end(), {{1, 40, 40, 0, 0}, {0, 1, 1, 0, 0}});
        all.insert(all.end(), rings.begin(), rings.end());
        all.push_back({3, 4, 1, 0, 0});
        return all;
    };
    CHECK(gathered(1) == should([](Point) { return true; }) && scene.rings.size() == 3);
    scene.sight = Field{60, 50, 1};
    scene.sight.at({2, 1}) = 0;
    CHECK(gathered(1) == should([](Point at) { return at != Point{2, 1}; }) && scene.rings.size() == 2);
    // The eye may be anywhere, and off the level; and it is enough that it, or the picture, is
    // another.
    for (Point eye : {Point{30, 20}, Point{59, 49}, Point{-3, -3}, Point{20, 20}}) {
        scene.eyeX = eye.x;
        scene.eyeY = eye.y;
        CHECK(gathered(1) == should([](Point at) { return at != Point{2, 1}; }));
    }
    for (const std::function<void()> &other : std::vector<std::function<void()>>{[&] { scene.eyeX++; }, [&] { scene.eyeY++; }, [&] { scene.zoom = 3; }, [&] { scene.width += 9; }, [&] { scene.height += 9; }}) {
        const std::size_t many = scene.things.size();
        other();
        CHECK(gathered(0) == should([](Point) { return true; }));
        CHECK(scene.zoom == 4 || scene.things.size() > many);
    }
}

// What a script lays on a level, puts there and stirs is in the scene that the picture is
// made of as soon as it says so, until the next level begins.
TEST(LevelOfAScript) {
    const std::string main = R"(
import rl;
import screen;
import voxel;
screen.open([cols = 40, rows = 20]);
var cube = voxel.model("cube.vox");
var does = [
  begins = fun() {
    voxel.level(9, 9);
    voxel.show(0, 0, 40, 20, 4, 4, 4);
  },
  lays = fun() {
    voxel.lay(4, 4, [[cube, -12, 5, 3, 0.5], [cube, 0, 1]]);
    voxel.stain(cube, 4, 4, 6);
  },
  hides = fun() { voxel.sight(rl.field(9, 9)); },
  changes = fun() { voxel.lay(4, 4, [[cube]]); },
  puts = fun() {
    voxel.put(cube, 5, 4);
    voxel.rings([[4, 4, 1, 2, 7]]);
  },
  clears = fun() { voxel.clear(); }
];
screen.run([key = fun(name) { does[name](); }]);
)";
    Grid grid;
    Script script(grid);
    script.setEcho(false);
    script.setReader([&](const std::filesystem::path &path, std::string &out) {
        out = path == "main.nox" ? main : voxFile(1, {0}, 3);
        return true;
    });
    script.load("main.nox");
    // All of it once that is done, each in a line.
    auto after = [&](const std::string &name) {
        script.key(name);
        const Scene &scene = script.scene();
        std::ostringstream said;
        for (std::size_t i = 0; i < scene.things.size(); i++) {
            const Placed &one = scene.things[i];
            said << (i < scene.lying ? "lies " : "stands ") << one.x << " " << one.y << " " << one.z << ", turn " << one.turn << ", late " << one.late;
            said << ", stain " << one.stain << " " << one.stainTurn << (one.look == Look::kMemory ? ", a memory\n" : "\n");
        }
        for (const Ring &ring : scene.rings) {
            said << "ring " << ring.x << " " << ring.y << " " << ring.strength << ", late " << ring.late << ", every " << ring.every << ", from " << ring.from << "\n";
        }
        return script.failed() ? script.error() : said.str();
    };
    CHECK(after("begins").empty());
    const std::string round = std::to_string(script.scene().models[0].round());
    CHECK(after("lays") ==
          "lies 4 4 -12, turn 5, late 3, stain 0 6\nlies 4 4 0, turn 1, late 0, stain -1 0\n"
          "ring 4 4 0.5, late 3, every " +
              round + ", from 0\n");
    CHECK(after("hides") == "lies 4 4 -12, turn 5, late 3, stain 0 6, a memory\nlies 4 4 0, turn 1, late 0, stain -1 0, a memory\n");
    CHECK(after("changes") == "lies 4 4 0, turn 0, late 0, stain -1 0, a memory\n");
    CHECK(after("puts") ==
          "lies 4 4 0, turn 0, late 0, stain -1 0, a memory\nstands 5 4 0, turn 0, late 0, stain -1 0\n"
          "ring 4 4 1, late 2, every 0, from 7\n");
    CHECK(after("clears") == "lies 4 4 0, turn 0, late 0, stain -1 0, a memory\nring 4 4 1, late 2, every 0, from 7\n");
    after("puts");
    CHECK(after("begins").empty());
    CHECK(after("changes") == "lies 4 4 0, turn 0, late 0, stain -1 0\n");
}

// What is only felt shows through all that is before it: a wall, and the water it is in.
TEST(Felt) {
    Pool pool;
    const std::vector<int> water{Pool::kBed, Pool::kWater};
    // How many pixels it changes, and whether the pointer finds it, with these others.
    auto shows = [&](Look look, const std::vector<int> &layers, int z, std::vector<Placed> others) {
        const Pool::Pixels before = pool.shows(layers, others);
        others.push_back({Pool::kPost, 4, 4, z, 0, 0, look});
        const std::size_t many = Pool::other(before, pool.shows(layers, others)).size();
        const std::vector<int> found = pool.scene.seen(Pool::kWide / 16, Pool::kMiddle / 8 - 1);
        return std::pair{many, std::find(found.begin(), found.end(), static_cast<int>(others.size()) - 1) != found.end()};
    };
    const std::vector<Placed> wall{{Pool::kBlock, 5, 5}, {Pool::kBlock, 6, 6}, {Pool::kBlock, 5, 5, 24}};
    pool.scene.width = Pool::kWide / 8;
    pool.scene.height = Pool::kMiddle / 4;
    const auto open = shows(Look::kFelt, {Pool::kFloor}, 0, {});
    CHECK(open.first > 500 && open.second);
    CHECK(shows(Look::kFelt, {Pool::kFloor}, 0, wall) == open && shows(Look::kFelt, water, -10, {}).first == open.first);
    CHECK((shows(Look::kLit, {Pool::kFloor}, 0, wall) == std::pair{std::size_t{0}, false}));
}

// Water mirrors what stands about it, upside down and from its own face.
TEST(Mirrors) {
    Pool pool;
    // From which row to which a thing changes the picture.
    std::map<std::pair<int, int>, std::pair<int, int>> reaches;
    for (int water : {Pool::kWater, Pool::kPuddle, Pool::kHigher}) {
        const Pool::Pixels still = pool.shows({Pool::kBed, water});
        auto reach = [&](const Placed &thing) {
            const std::vector<Point> all = Pool::other(still, pool.shows({Pool::kBed, water}, {thing}));
            return std::pair{all.front().y, all.back().y};
        };
        for (int z : {8, 10}) reaches[{water, z}] = reach({Pool::kPost, 4, 4, z});
        // (What lies flat is not seen in it, nor is what is only felt, or is under it.)
        CHECK(reach({Pool::kPlate, 4, 4, 0}).second < 7 && reach({Pool::kPost, 4, 4, 8, 0, 0, Look::kFelt}).second < 0);
        CHECK((reach({Pool::kPost, 4, 4, -21}) == std::pair{-10, 33}));
    }
    // It is as deep in the water as it is high over that. Two voxels are four pixels.
    const auto [high, deep] = reaches[{Pool::kWater, 8}];
    CHECK(high < -60 && std::abs(high + deep) <= 2);
    CHECK((reaches[{Pool::kWater, 10}] == std::pair{high - 4, deep + 4}));
    // The faces of the others are two and six voxels higher, and so much less of it is
    // over those.
    CHECK((reaches[{Pool::kPuddle, 8}] == std::pair{high, deep - 8} && reaches[{Pool::kPuddle, 10}] == std::pair{high - 4, deep - 4}));
    CHECK((reaches[{Pool::kHigher, 8}] == std::pair{high, deep - 24} && reaches[{Pool::kHigher, 10}] == std::pair{high - 4, deep - 20}));

    // A stain on its top is not seen there, for that shows it from below.
    const std::vector<int> water{Pool::kBed, Pool::kWater};
    Placed stained{Pool::kTable, 4, 4, 8};
    const Pool::Pixels clean = pool.shows(water, {stained});
    stained.stain = Pool::kStain;
    const std::vector<Point> spilled = Pool::other(clean, pool.shows(water, {stained}));
    CHECK(!spilled.empty() && spilled.back().y < -10);
    // What is behind one who wades is seen right before that.
    const Placed wades{Pool::kPost, 4, 4, -6};
    const std::vector<Point> behind = Pool::other(pool.shows(water, {wades}), pool.shows(water, {wades, {Pool::kPost, 3, 3, 8}}));
    CHECK(std::any_of(behind.begin(), behind.end(), [](Point at) { return std::abs(at.x) < 8 && at.y > 0; }));
    // One beside the water is seen in it too, though its middle is not over it. (It is
    // on no row under -4 itself, and no shadow falls on what is remembered.)
    pool.look = Look::kMemory;
    Placed block{Pool::kBlock, 1, 6};
    block.dx = -4;
    CHECK(Pool::other(pool.shows(water), pool.shows(water, {block})).back().y > 0);
    // The sides of water that is higher than the floor mirror nothing: its face ends
    // on row 149.
    const std::vector<int> higher{Pool::kBed, Pool::kHigher};
    CHECK(Pool::other(pool.shows(higher), pool.shows(higher, {{Pool::kPost, 6, 6, 8}})).back().y == 149);
    // Its bed takes nothing away of what it mirrors, though that is higher than the floor.
    auto seen = [&](const std::vector<int> &layers) { return Pool::other(pool.shows(layers), pool.shows(layers, {{Pool::kPost, 4, 4, 8}})); };
    CHECK(seen({Pool::kPond}) == seen(higher));
    // Right under what stands on the face its image begins.
    for (const auto &[layers, z] : {std::pair{water, -1}, std::pair{higher, 5}}) {
        std::set<int> rows;
        for (const Point at : Pool::other(pool.shows(layers), pool.shows(layers, {{Pool::kPost, 4, 4, z}}))) {
            if (at.x == 0) rows.insert(at.y);
        }
        CHECK(static_cast<int>(rows.size()) == *rows.rbegin() - *rows.begin() + 1);
    }
}

// What else is seen through, a cloud or a glass, lies over water as over stone.
TEST(Veils) {
    Pool pool;
    const std::vector<int> water{Pool::kBed, Pool::kWater};
    const Pool::Pixels wet = pool.shows(water);
    const Pool::Pixels dry = pool.shows({Pool::kBed});
    const Placed pane{Pool::kHigher, 4, 4};
    const Pool::Pixels over = pool.shows(water, {pane});
    const Pool::Pixels bare = pool.shows({Pool::kBed}, {pane});
    int many = 0;
    for (const Point at : Pool::other(wet, over)) {
        // (Not half of what is behind it is left.)
        const double less = (Pool::red(wet, at) - Pool::red(dry, at)) * 115 / 256.0;
        CHECK(std::abs(Pool::red(over, at) - Pool::red(bare, at) - less) <= 1);
        many += std::abs(less) > 4 ? 1 : 0;
    }
    CHECK(many > 1000);
    // But under water it does not show, up to its face.
    const Placed deep{Pool::kWeed, 4, 4, -10};
    const Placed upTo{Pool::kWeed, 4, 4, -9};
    CHECK(pool.shows(water, {deep}) == wet && pool.shows({Pool::kBed}, {deep}) != dry && pool.shows(water, {upTo}) != wet);

    // Of two solid voxels in one place the later placed shows.
    const Pool::Pixels wider = pool.shows({Pool::kStain});
    CHECK(pool.shows({Pool::kPlate, Pool::kStain}) == wider && pool.shows({Pool::kStain, Pool::kPlate}) != wider);
}

// A ring runs out on the water from its tick on, and again and again if it is said
// after how many.
TEST(Rings) {
    Pool pool;
    const std::vector<int> water{Pool::kBed, Pool::kWater};
    // How many pixels it changes at each tick, and how much paler they are at the most:
    // whole voxels, and nothing but water.
    auto runs = [&](int face, const Ring &ring) {
        const Pool::Pixels dry = pool.shows({Pool::kBed});
        const Pool::Pixels still = pool.shows({Pool::kBed, face});
        pool.shows({Pool::kBed, face}, {}, {ring});
        std::vector<int> many;
        std::vector<int> pale;
        for (long tick = 0; tick < 80; tick++) {
            const Pool::Pixels now = pool.at(tick);
            const std::vector<Point> all = Pool::other(still, now);
            pale.push_back(0);
            for (std::size_t i = 0; i < all.size(); i++) {
                CHECK(Pool::red(still, all[i]) != Pool::red(dry, all[i]) && (i ^ 1) < all.size() && all[i].y == all[i ^ 1].y && std::abs(all[i].x - all[i ^ 1].x) == 1);
                pale.back() = std::max(pale.back(), Pool::red(now, all[i]) - Pool::red(still, all[i]));
            }
            many.push_back(static_cast<int>(all.size()));
        }
        return std::pair{many, pale};
    };
    const auto [strong, bright] = runs(Pool::kWater, {4, 2.25, 1, 45, 40});
    const auto [weak, dim] = runs(Pool::kWater, {4, 2.25, 0.5, 5, 0});
    for (int tick = 0; tick < 80; tick++) {
        const auto at = static_cast<std::size_t>(tick);
        CHECK((strong[at] > 0) == (tick % 40 >= 5 && tick % 40 < 20) && (tick < 40 || strong[at] == strong[at - 40]));
        CHECK((weak[at] > 0) == (tick >= 5 && tick < 10));
    }
    CHECK(!pool.painter.paint(pool.scene, Pool::kWide, 2 * Pool::kMiddle, 2, 81));
    // The weaker one is less pale; and as one goes on, more and more gaps come into it.
    CHECK(0 < dim[7] && dim[7] < bright[7]);
    const std::vector<int> many = runs(Pool::kWater, {4, 4, 1, 0, 0}).first;
    CHECK(many == runs(Pool::kHigher, {4, 4, 1, 0, 0}).first);
    const auto dense = [&](int tick) { return static_cast<double>(many[static_cast<std::size_t>(tick)]) / (1 + 3 * tick); };
    CHECK(dense(4) > 1.1 * dense(8) && dense(8) > 1.1 * dense(12));
    // One that begins farther out is at once where that comes to later, and goes no
    // farther; but the gaps come into it as if it had begun in the middle.
    const std::vector<int> wide = runs(Pool::kWater, {4, 4, 1, 0, 0, 6}).first;
    for (std::size_t tick = 0; tick < 20; tick++) {
        CHECK(tick < 4 ? wide[tick] == many[tick + 2] : wide[tick] >= many[tick + 2]);
        CHECK((wide[tick] > 0) == (many[tick + 2] > 0));
    }
    CHECK(wide[4] > 1.1 * many[6]);
    // On the blackest water it still has the colour of the light, and it is brighter
    // where it runs toward that.
    const Ring ring{4, 4, 1, 0, 0};
    pool.scene.light = {9, 9, {1.0F, 0.0F, 0.0F}};
    for (int i = 0; i < 45; i++) pool.scene.light.at({i % 5, i / 5})[0] = 0.9F;
    pool.scene.water.fill({});
    const Pool::Pixels black = pool.shows(water);
    const Pool::Pixels lit = pool.shows(water, {}, {ring}, 8);
    std::array<int, 2> most{};
    for (const Point at : Pool::other(black, lit)) {
        int &side = most[at.x + 2 * at.y > 0 ? 1 : 0];
        side = std::max(side, Pool::red(lit, at) - Pool::red(black, at));
    }
    CHECK(most[0] > 40 && most[1] > most[0] * 3 / 2);
    pool.scene.light = {0, 0};
    pool.scene.water.fill({0.5F, 0.6F, 0.9F});

    // What it runs through is not mirrored as it was, until it has gone by: it stirs
    // twelve voxels, and is 25 from the middle at this tick.
    const Placed post{Pool::kPost, 4, 4};
    const std::vector<Point> stirred = Pool::other(pool.shows(water, {post}), pool.shows(water, {post}, {ring}, 8));
    CHECK(static_cast<int>(stirred.size()) > many[8] * 5 / 4);
    for (const Point at : stirred) {
        const double away = std::hypot(at.x / 2.0, at.y - 2) / std::sqrt(2);
        CHECK(away > 12 && away < 27);
    }
    // As it runs on, and as a thing comes and goes, all is as if painted anew. (No
    // shadow comes with it on what is remembered; and no light of its own to a ring
    // that is as far as the corners of the cell.)
    pool.look = Look::kMemory;
    pool.shows(water, {post}, {ring});
    for (long tick = 1; tick < 16; tick++) CHECK(pool.at(tick) == pool.anew(tick));
    for (int i = 0; i < 64; i++) {
        const std::vector<int> layers{Pool::kBed, i / 16 % 2 == 0 ? Pool::kWater : Pool::kHigher};
        const long tick = i < 32 ? 3 : 7;
        Placed thing = post;
        thing.dx = 4 + i % 8;
        thing.dy = i / 8 % 2;
        const Pool::Pixels with = pool.shows(layers, {thing}, {ring}, tick);
        CHECK(with == pool.anew(tick));
        const Pool::Pixels without = pool.shows(layers, {}, {ring}, tick);
        CHECK(without == pool.anew(tick));
    }

    // It runs on the water it begins on, and on none beside that which is higher or
    // lower. Where there is none it does not begin.
    std::vector<Placed> step;
    for (int y = 2; y < 7; y++) step.push_back({Pool::kHigher, 5, y, -12});
    const Pool::Pixels even = pool.shows(water);
    const Pool::Pixels above = pool.shows(water, step);
    const Pool::Pixels evenly = pool.shows(water, {}, {ring}, 8);
    const Pool::Pixels under = pool.shows(water, step, {ring}, 8);
    const Pool::Pixels over = pool.shows(water, step, {{5, 4, 1, 0, 0}}, 8);
    bool climbs = false;
    bool falls = false;
    int higher = 0;
    for (std::size_t i = 0; i < even.size(); i++) {
        const bool up = even[i] != above[i];
        climbs = climbs || under[i] != (up ? above[i] : evenly[i]);
        falls = falls || (!up && over[i] != above[i]);
        higher += over[i] != above[i] ? 1 : 0;
    }
    CHECK(!climbs && !falls && higher > 100);
    CHECK(Pool::other(even, pool.shows(water, {}, {{1, 4, 1, 0, 0}}, 8)).empty());
    // On a pool that stands in a lower one it begins on the upper, whatever hangs over it
    // or grows in it.
    const Pool::Pixels pond = pool.shows({Pool::kPond}, {}, {ring}, 8);
    CHECK(pond != pool.shows({Pool::kPond}) && pond == pool.shows({Pool::kBed, Pool::kWater, Pool::kPond}, {}, {ring}, 8));
    CHECK(static_cast<int>(Pool::other(pool.shows({Pool::kPond, Pool::kPane}), pool.shows({Pool::kPond, Pool::kPane}, {}, {ring}, 8)).size()) > many[8] / 2);
    CHECK(pond == pool.shows({Pool::kPond, Pool::kWeed}, {}, {ring}, 8));
    // (All is painted anew when only the water it begins on is another.)
    pool.shows(water, {}, {ring}, 12);
    const Pool::Pixels raised = pool.shows(water, {{Pool::kHigher, 4, 4, -12}}, {ring}, 12);
    CHECK(raised == pool.anew(12));

    // Whatever is mirrored from beyond an edge of the picture and moved by a ring,
    // it shows there what a wider one does.
    pool.shows(water, {post}, {ring});
    for (int i = 0; i < 9 * 9; i++) {
        pool.scene.eyeX = 4 + (i % 9 - 2) / 8.0;
        pool.scene.eyeY = 4 + (i / 9 - 2) / 8.0;
        auto framed = [&](int margin) {
            pool.painter.paint(pool.scene, 40 + 2 * margin, 24 + 2 * margin, 2, 8);
            return inside(pool.painter.picture(), margin);
        };
        CHECK(framed(0) == framed(80));
    }
}

// A lamp lights the sides that look to it, glints on edges, and casts the shade of
// what stands in its light, voxel by voxel from its foot on.
TEST(Lamps) {
    Pool pool;
    Field open{9, 9};
    pool.scene.opaque = open;
    auto lamps = [&](const std::vector<Point> &at, double radius = 7) {
        pool.scene.lamps.clear();
        for (const Point one : at) pool.scene.lamps.push_back(hung(pool.scene.opaque, {one, radius, {255, 255, 255}}));
    };
    // The picture where a model casts its shade, and where it does not.
    auto both = [&](int model, const std::vector<int> &layers, const std::vector<Placed> &things) {
        pool.scene.models[static_cast<std::size_t>(model)].casts = false;
        const Pool::Pixels lit = pool.shows(layers, things);
        pool.scene.models[static_cast<std::size_t>(model)].casts = true;
        return std::pair{lit, pool.shows(layers, things)};
    };
    // On every voxel of the ground, so high, there is shade just where a post, 4 voxels
    // wide and 24 high, is before the lamp: all of it, or nothing.
    const std::vector<int> floor{Pool::kFloor};
    auto shaded = [&](const std::vector<int> &layers, int high, const Placed &post, Point lamp) {
        lamps({lamp});
        const auto [lit, dark] = both(Pool::kPost, layers, {post});
        const Body body{Rows(static_cast<std::size_t>(kCellVoxels * 24), 15U << 14), {14, 14, 0}, {18, 18, 24}};
        const int fromX = (post.x - post.y) * 64;
        const int fromY = (post.x + post.y - 8) * 32 - 2 * post.z;
        int many = 0;
        for (int i = 0; i < 2 * Pool::kMiddle * Pool::kWide; i++) {
            const Point at{i % Pool::kWide - Pool::kWide / 2, i / Pool::kWide - Pool::kMiddle};
            // (But where the post itself is seen.)
            if (std::abs(at.x - fromX) < 9 && at.y > fromY - 54 && at.y < fromY + 9) continue;
            // (The top of a voxel is two pixels wide and high.)
            const int across = (at.x + 1) >> 1;
            const int down = at.y + 2 * high;
            const int along = 288 + down - ((down ^ across) & 1);
            const Place from{(along + across) / 2 + 0.5 - 32 * post.x, (along - across) / 2 + 0.5 - 32 * post.y, 0.25 - post.z};
            const bool behind = stops(body, from, {32.0 * (lamp.x - post.x) + 16, 32.0 * (lamp.y - post.y) + 16, 48.0 - post.z});
            const int bright = Pool::red(lit, at);
            const int left = Pool::red(dark, at);
            CHECK(behind ? left * 100 < bright * 70 && left * 100 > bright * 45 : left == bright);
            many += behind ? 1 : 0;
        }
        return many;
    };
    CHECK(shaded(floor, 0, {Pool::kPost, 3, 4}, {1, 4}) > 1500);
    CHECK(shaded(floor, 0, {Pool::kPost, 5, 3}, {6, 5}) > 2000);
    // On the bottom of a pool it is right under where it would be on the ground.
    CHECK(shaded({Pool::kBed}, -9, {Pool::kPost, 4, 4, -9}, {3, 3}) > 400);

    // There is none on what is remembered, or of what is on the lamp's own cell or
    // only felt; and nobody takes light from what is on the same cell, but the ground
    // and what belongs to it does.
    auto casts = [&](int model, const std::vector<Placed> &things) {
        const auto [lit, dark] = both(model, floor, things);
        return Pool::other(lit, dark);
    };
    const Placed post{Pool::kPost, 4, 4};
    CHECK(!casts(Pool::kPost, {{Pool::kPost, 3, 4}}).empty() && casts(Pool::kPost, {{Pool::kPost, 3, 3}}).empty());
    CHECK(casts(Pool::kPost, {{Pool::kPost, 3, 4, 0, 0, 0, Look::kFelt}}).empty());
    // (Nor of whoever is on its way from there to the next cell, up to the middle.)
    for (const auto &[x, y] : std::vector<std::pair<int, int>>{{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}}) {
        const auto goes = [&](int far) { return !casts(Pool::kPost, {{Pool::kPost, 3, 3, 0, 0, 0, Look::kLit, -1, x * far, y * far}}).empty(); };
        CHECK(!goes(kCellVoxels / 4) && !goes(kCellVoxels / 2) && goes(kCellVoxels * 3 / 4));
    }
    pool.look = Look::kMemory;
    CHECK(casts(Pool::kPost, {{Pool::kPost, 3, 4}}).empty());
    pool.look = Look::kLit;
    lamps({{1, 4}});
    // (The top of the lower post is in the middle of rows -22 to -15.)
    Placed low{Pool::kPost, 4, 4, -10};
    Placed high{Pool::kPost, 4, 4};
    low.dx = 8;
    high.dx = -8;
    auto dims = [&] {
        const std::vector<Point> all = casts(Pool::kPost, {low, high});
        return std::any_of(all.begin(), all.end(), [](Point at) { return at.x == 16 && at.y == -19; });
    };
    CHECK(!dims());
    high.x--;
    high.dx += kCellVoxels;
    CHECK(dims());
    const std::vector<Point> laid = casts(Pool::kPost, {{Pool::kBlock, 4, 4, -12}, {Pool::kPost, 4, 4, 12}});
    CHECK(std::any_of(laid.begin(), laid.end(), [](Point at) { return at.x > 9 && at.y > -24 && at.y < -4; }));

    // What is in the shade of another is so where it is seen in the water, too: as much
    // of it, and as far down as it is high. (Black water shows nothing else as bright.
    // Its place on the ground is 64 pixels left of the middle and 36 under it, and from
    // 28 on only its sides are seen.)
    const std::vector<int> water{Pool::kBed, Pool::kWater};
    lamps({{4, 8}});
    pool.scene.water.fill({});
    const auto [clear, dim] = both(Pool::kPost, water, {{Pool::kHung, 4, 5}, {Pool::kPost, 4, 7, 14}});
    std::array<int, 2> dimmed{};
    std::array<int, 2> reach{};
    for (const Point at : Pool::other(clear, dim)) {
        const int away = std::abs(at.y - 36);
        if (std::abs(at.x + 64) > 12 || away < 28 || Pool::red(clear, at) - Pool::red(dim, at) < 16) continue;
        const int side = at.y > 36 ? 1 : 0;
        dimmed.at(side)++;
        reach.at(side) = std::max(reach.at(side), away);
    }
    CHECK(dimmed[0] > 80 && std::abs(dimmed[1] - dimmed[0]) < dimmed[0] / 5);
    CHECK(reach[0] < 46 && std::abs(reach[1] - reach[0]) < 4);
    // (And so it is where the picture ends before that other.)
    pool.scene.eyeX = 4.625;
    pool.scene.eyeY = 5.625;
    auto framed = [&](int margin) {
        pool.painter.paint(pool.scene, 40 + 2 * margin, 24 + 2 * margin, 2, 0);
        return inside(pool.painter.picture(), margin);
    };
    CHECK(framed(0) == framed(80));
    pool.scene.eyeX = pool.scene.eyeY = 4;
    pool.scene.water.fill({0.5F, 0.6F, 0.9F});

    // The three sides of a block that are seen, by where the lamp is.
    auto sides = [&](const std::vector<Point> &at, double radius = 7) {
        lamps(at, radius);
        const Pool::Pixels all = pool.shows(floor, {{Pool::kBlock, 4, 4}});
        return std::array{Pool::red(all, {0, -48}), Pool::red(all, {-32, -8}), Pool::red(all, {32, -8})};
    };
    const auto plain = sides({});
    const auto left = sides({{4, 6}});
    const auto right = sides({{6, 4}});
    CHECK(left[0] == plain[0] && left[1] > plain[1] * 8 / 10 && left[2] < plain[2] * 6 / 10);
    CHECK(right[0] == plain[0] && right[2] > plain[2] * 8 / 10 && right[1] < plain[1] * 6 / 10);
    CHECK((sides({{4, 4}}) == plain));
    const Pool::Pixels goes = pool.shows(floor, {{Pool::kBlock, 5, 4, 0, 0, 0, Look::kLit, -1, -kCellVoxels / 2, -kCellVoxels / 2}});
    CHECK((std::array{Pool::red(goes, {64, -48}), Pool::red(goes, {32, -8}), Pool::red(goes, {96, -8})} == plain));
    // (Whoever stands on its cell, that is: of the tile there only what is in the
    // middle, and not what looks out of the cell.)
    for (const int model : {Pool::kBlock, Pool::kPost}) {
        const Point at = model == Pool::kBlock ? Point{32, 4} : Point{4, -6};
        lamps({});
        const int before = Pool::red(pool.shows(floor, {{model, 4, 4, -12}}), at);
        lamps({{4, 4}});
        const int under = Pool::red(pool.shows(floor, {{model, 4, 4, -12}}), at);
        CHECK(model == Pool::kBlock ? under < before * 6 / 10 : under == before);
    }
    // (So is the lowest voxel of a side, right on the ground.)
    lamps({{6, 4}});
    const Pool::Pixels foot = pool.shows(floor, {{Pool::kBlock, 4, 4}});
    CHECK(Pool::red(foot, {-8, 26}) == Pool::red(foot, {-8, 24}));
    // Each of two lamps gives its share; and one that is nearer gives more.
    const auto two = sides({{4, 6}, {6, 4}});
    CHECK(two[1] < left[1] && two[1] > right[1] && two[2] < right[2] && two[2] > left[2]);
    CHECK(sides({{4, 7}, {6, 4}})[1] < two[1]);
    // As far as its light goes a lamp casts shades.
    lamps({{1, 4}}, 3);
    const std::vector<Point> far = casts(Pool::kPost, {{Pool::kPost, 3, 4}});
    CHECK(std::find(far.begin(), far.end(), Point{23, 19}) != far.end());
    // None shines that is too far, or behind what is opaque.
    CHECK((sides({{1, 4}}, 2) == plain) && (sides({{1, 4}}, 3) != plain));
    for (int y = 0; y < 9; y++) pool.scene.opaque.at(2, y) = 1;
    CHECK((sides({{1, 4}}) == plain));
    pool.scene.opaque = open;
    // The same come from every side where nothing but the block is in sight.
    for (const Point at : {Point{1, 4}, Point{4, 1}, Point{7, 4}, Point{4, 7}}) {
        const auto all = sides({at});
        pool.look = Look::kMemory;
        CHECK(all != plain && sides({at}) == all);
        pool.look = Look::kLit;
    }
    // Into the ground light comes from right over it, whatever is there.
    lamps({});
    const Placed sunk{Pool::kPost, 4, 4, -26};
    const Pool::Pixels under = pool.shows({Pool::kBed}, {sunk});
    CHECK(under != pool.shows({Pool::kBed}));
    lamps({{4, 6}});
    CHECK(under == pool.shows({Pool::kBed}, {sunk}));

    // An edge glints in the light of a lamp, both sides of it: more than its top does,
    // though one looks away. One that may go on beside the cell does not.
    lamps({});
    const Pool::Pixels dull = pool.shows(floor, {post});
    lamps({{4, 6}});
    const Pool::Pixels bright = pool.shows(floor, {post});
    // (The nearest voxel of its top is on rows -46 to -43.)
    for (const Point at : {Point{0, -45}, Point{-2, -44}, Point{2, -45}}) CHECK(Pool::red(bright, at) > Pool::red(dull, at) * 12 / 10);
    CHECK(Pool::red(bright, {0, -49}) == Pool::red(dull, {0, -49}) && Pool::red(bright, {2, -41}) < Pool::red(dull, {2, -41}) * 6 / 10);
    // (And that of a block on rows -18 to -15.)
    const Pool::Pixels block = pool.shows(floor, {{Pool::kBlock, 4, 4}});
    CHECK(Pool::red(block, {0, -18}) == plain[0] && Pool::red(block, {0, -16}) == Pool::red(block, {0, -13}));

    // As lamps and things come and go all is as if painted anew.
    pool.scene.models[Pool::kTable].casts = true;
    for (int i = 0; i < 48; i++) {
        lamps({{i % 9, 2 + i % 5}, {5, 3}}, i % 7 == 0 ? 2 : 6);
        Placed other{Pool::kTable, 4, 5 - i / 3 % 2, i % 3};
        other.dx = i / 4 % 4;
        const Pool::Pixels shown = pool.shows(i % 4 < 2 ? floor : water, {{i % 2 == 0 ? Pool::kPost : Pool::kPlate, 3 + i / 8 % 3, 3}, other});
        CHECK(shown == pool.anew(0));
    }
    // (So it is once other models have their numbers.)
    const std::vector<Placed> same{{Pool::kPost, 3, 3}};
    pool.shows(floor, same);
    std::swap(pool.scene.models[Pool::kPost], pool.scene.models[Pool::kTable]);
    pool.scene.set++;
    const Pool::Pixels others = pool.shows(floor, same);
    CHECK(others == pool.anew(0));

    // A lamp hangs over the middle of its cell; in a wall that is open at one side only,
    // right before that.
    for (int y = 0; y < 9; y++) open.at(3, y) = 1;
    auto hangs = [&](Point at) {
        const Lamp lamp = hung(open, {at, 5, {}});
        return std::array{lamp.x, lamp.y};
    };
    CHECK((hangs({5, 4}) == std::array{176.0, 144.0} && hangs({3, 4}) == std::array{112.0, 144.0}));
    open.at(2, 4) = open.at(1, 3) = open.at(1, 5) = 1;
    CHECK((hangs({1, 4}) == std::array{48.0, 144.0}));
    CHECK((hangs({3, 4}) == std::array{132.0, 144.0} && hangs({0, 0}) == std::array{16.0, 16.0}));
    for (int x = 0; x < 9; x++) open.at(x, 0) = 1;
    CHECK((hangs({5, 0}) == std::array{176.0, 36.0}));
    // Its light fades out a cell beyond its radius.
    const Light light{{0, 0}, 3, {}};
    CHECK(light.strength(0) == 1 && light.strength(2) == 0.75 && light.strength(3) > 0.4 && light.strength(4) == 0 && light.strength(9) == 0);
}

// What is kept of the light from picture to picture is as if it were all found anew,
// whatever one thing of all it goes by changes.
TEST(Kept) {
    Pool pool;
    Scene &scene = pool.scene;
    std::uint32_t state = 5;
    auto dice = [&](int sides) {
        state = state * 1664525 + 1013904223;
        return static_cast<int>((state >> 8) % static_cast<std::uint32_t>(sides));
    };
    const int wall = static_cast<int>(scene.models.size());
    scene.models.push_back(Pool::made({{0, 32, 0, 50}}));
    scene.models[Pool::kPost].casts = scene.models[Pool::kTable].casts = true;
    const std::vector<int> floor{Pool::kFloor};
    std::vector<Placed> strewn;
    for (int i = 0; i < 16; i++) strewn.push_back({std::array<int, 4>{Pool::kPost, Pool::kBlock, Pool::kTable, wall}[static_cast<std::size_t>(i % 4)], dice(9), dice(9), 0, 0, 0, Look::kLit, -1, dice(32) - 16, dice(32) - 16});
    pool.shows(floor, strewn);
    scene.light = {9, 9, {0.6F, 0.6F, 0.6F}};
    scene.opaque = Field{9, 9};
    scene.lamps = {hung(scene.opaque, {{3, 4}, 5, {255, 200, 150}}), hung(scene.opaque, {{6, 2}, 4, {150, 200, 255}})};
    auto one = [&]() -> Placed & { return scene.things[static_cast<std::size_t>(dice(static_cast<int>(strewn.size())))]; };
    auto ground = [&]() -> Placed & { return scene.things[strewn.size() + static_cast<std::size_t>(dice(81))]; };
    auto lamp = [&]() -> Lamp & { return scene.lamps[static_cast<std::size_t>(dice(2))]; };
    double another = 1;
    const std::vector<std::function<void()>> changes{
        [&] { one().z = dice(30) - 12; },
        [&] { one().dx = dice(32) - 16; },
        [&] { one().y = dice(9); },
        [&] { std::swap(one().model, one().model); },
        [&] { one().look = static_cast<Look>(dice(4)); },
        [&] { ground().look = static_cast<Look>(dice(2)); },
        [&] { scene.light.at(dice(9), dice(9)) = {0.2F * static_cast<float>(dice(6)), 0.5F, 1}; },
        [&] { lamp().light.color.g = static_cast<std::uint8_t>(100 + dice(150)); },
        [&] { lamp().light.radius = 2 + dice(9) / 2.0; },
        [&] { lamp() = hung(scene.opaque, {{dice(9), dice(9)}, 5, {255, 200, 150}}); },
        [&] { std::swap(scene.opaque.at(dice(9), dice(9)), another); },
    };
    for (std::size_t i = 0; i < 20 * changes.size(); i++) {
        changes[i % changes.size()]();
        scene.changes++;
        CHECK(pool.at(0) == pool.anew(0));
    }

    // The soft shade is the same wherever on their cells all things are.
    scene.light = {0, 0};
    scene.lamps.clear();
    auto beside = [&](int by) {
        pool.shows(floor, strewn);
        for (Placed &thing : scene.things) std::tie(thing.dx, thing.dy) = std::pair{thing.dx + by, thing.dy + by};
        scene.eyeX = scene.eyeY = 4 + by / static_cast<double>(kCellVoxels);
        scene.changes++;
        return pool.at(0);
    };
    const Pool::Pixels middle = beside(0);
    for (int by = -kCellVoxels / 2; by < kCellVoxels / 2; by += kBlockVoxels) CHECK(beside(by) == middle);
    // Ground goes over into a memory only beside ground that is one.
    scene.eyeX = scene.eyeY = 4;
    pool.shows(floor);
    scene.things.push_back({Pool::kPost, 4, 4});
    auto stands = [&](Look look) {
        scene.things.back().look = look;
        scene.changes++;
        return pool.at(0);
    };
    const Pool::Pixels lit = stands(Look::kLit);
    for (const Point at : Pool::other(lit, stands(Look::kMemory))) CHECK(std::abs(at.x) < 12);
}

// Light goes straight from a lamp to a voxel, but for what stands in its way; and
// nothing does but where it may.
TEST(Rays) {
    std::uint32_t state = 7;
    auto next = [&](int many) {
        state = state * 1664525 + 1013904223;
        return static_cast<int>(state >> 8) % many;
    };
    auto near = [&](int most) { return next(most * 1000) / 1000.0; };
    int stopped = 0;
    int within = 0;
    for (int round = 0; round < 400; round++) {
        // Some voxels in a corner of a cell, now many and now few.
        Body body{Rows(static_cast<std::size_t>(kCellVoxels * 24)), {kCellVoxels, kCellVoxels, 24}, {0, 0, 0}};
        std::vector<std::array<int, 3>> voxels;
        const std::array<int, 3> corner{next(24), next(24), next(16)};
        for (int i = 0; i < 1 + round % 40; i++) {
            const std::array<int, 3> voxel{corner[0] + next(8), corner[1] + next(8), corner[2] + next(8)};
            voxels.push_back(voxel);
            body.solid[static_cast<std::size_t>(voxel[2] * kCellVoxels + voxel[1])] |= 1U << voxel[0];
            for (std::size_t j = 0; j < 3; j++) {
                body.from[j] = std::min(body.from[j], voxel[j]);
                body.to[j] = std::max(body.to[j], voxel[j] + 1);
            }
        }
        const Place at{32.0 * (next(3) - 1), 32.0 * (next(3) - 1), static_cast<double>(next(12) - 4)};
        const Place lamp{near(300) - 150, near(300) - 150, 48};
        // Places about as far behind them as they are high, and the box these are in.
        std::vector<Place> places;
        Box box{lamp, lamp};
        for (int i = 0; i < 40; i++) {
            const std::array<int, 3> &voxel = voxels[static_cast<std::size_t>(i) % voxels.size()];
            const double far = 0.8 + near(2);
            Place place{};
            for (std::size_t j = 0; j < 3; j++) {
                place[j] = lamp[j] + (at[j] + voxel[j] - 2 + near(5) - lamp[j]) * far;
                box.from[j] = i == 0 ? place[j] : std::min(box.from[j], place[j]);
                box.to[j] = i == 0 ? place[j] : std::max(box.to[j], place[j]);
            }
            places.push_back(place);
        }
        const std::optional<Box> part = shades(body, at, lamp, box);
        for (const Place &from : places) {
            // Whether the way goes through any of its voxels.
            const bool dark = std::any_of(voxels.begin(), voxels.end(), [&](const std::array<int, 3> &voxel) {
                double begins = 0;
                double ends = 1;
                for (std::size_t j = 0; j < 3; j++) {
                    const double one = (at[j] + voxel[j] - from[j]) / (lamp[j] - from[j]);
                    const double other = (at[j] + voxel[j] + 1 - from[j]) / (lamp[j] - from[j]);
                    begins = std::max(begins, std::min(one, other));
                    ends = std::min(ends, std::max(one, other));
                }
                return begins < ends;
            });
            CHECK(stops(body, {from[0] - at[0], from[1] - at[1], from[2] - at[2]}, {lamp[0] - at[0], lamp[1] - at[1], lamp[2] - at[2]}) == dark);
            CHECK(!dark || (part && part->meets({from, from})));
            stopped += dark ? 1 : 0;
            within += part && part->meets({from, from}) ? 1 : 0;
        }
    }
    CHECK(stopped > 4000 && within > stopped);
    const Box one{{0, 0, 0}, {2, 2, 2}};
    CHECK(one.meets({{2, 1, 1}, {3, 3, 3}}) && !one.meets({{0, 0, 3}, {2, 2, 4}}) && !one.meets({{0, -2, 0}, {2, -1, 2}}));
    // Straight along the grid too.
    const Body wall{Rows(static_cast<std::size_t>(kCellVoxels * 4), 1U << 5), {5, 0, 0}, {6, kCellVoxels, 4}};
    CHECK(stops(wall, {0, 3, 2}, {9, 3, 2}) && stops(wall, {9, 3.5, 2.5}, {0, 3.5, 2.5}) && stops(wall, {5.5, 3, 0}, {5.5, 3, 9}));
    CHECK(!stops(wall, {0, 3, 4}, {9, 3, 4}) && !stops(wall, {0, 3, 2}, {4, 3, 2}) && !stops(wall, {6, 0, 0}, {6, 9, 3}));
    // A post half as high as the lamp darkens as much ground behind it as there is
    // from that to it, and nothing above that.
    const Body post{Rows(static_cast<std::size_t>(kCellVoxels * 24), 15U << 14), {14, 14, 0}, {18, 18, 24}};
    const auto ground = shades(post, {0, 0, 0}, {-46, 16, 48}, {{-200, -200, 0}, {200, 200, 0}});
    CHECK(ground && ground->from[0] == 14 && ground->to[0] == 82 && ground->from[1] == 12 && ground->to[1] == 20);
    CHECK(!shades(post, {0, 0, 0}, {-46, 16, 48}, {{19, 0, 24}, {200, 200, 48}}) && !shades(post, {0, 0, 0}, {-46, 16, 48}, {{-200, -200, 0}, {13, 200, 9}}));
}
