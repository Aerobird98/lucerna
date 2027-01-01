// What an eye among the voxels of a scene sees, and what a body there meets.
#include "voxel/tracer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <numbers>
#include <optional>
#include <set>
#include <utility>
#include <vector>

#include "core/cells.hpp"
#include "core/crew.hpp"
#include "test.hpp"
#include "voxel/ground.hpp"
#include "voxel/rays.hpp"
#include "voxel/scene.hpp"
#include "voxel/tones.hpp"
#include "voxel/volume.hpp"
#include "voxels.hpp"

using namespace lucerna;

namespace {

constexpr double kQuarter = std::numbers::pi / 2;
constexpr double kNever = std::numeric_limits<double>::infinity();

using Spot = std::array<int, 3>;  // A voxel, from the corner of the level and the ground.

// Numbers as if thrown, the same each time.
struct Dice {
    std::uint32_t state = 7;
    int next(int many) {
        state = state * 1664525 + 1013904223;
        return static_cast<int>(state >> 8) % many;
    }
    double near(int most) { return next(most * 1000) / 1000.0; }
};

// A level with a few voxels, or a heap of them, on each of 9 by 9 cells, or beside it.
Scene strewn(Dice &dice) {
    Scene scene;
    for (int i = 0; i < 12; i++) {
        std::vector<std::uint32_t> voxels;
        const int wide = 4 + dice.next(20);
        for (int j = 0; j < 4 + 8 * (i % 4); j++) voxels.push_back(static_cast<std::uint32_t>(dice.next(wide) | dice.next(wide) << 8 | dice.next(wide) << 16));
        std::string error;
        scene.models.push_back(Model::read(voxFile(kCellVoxels, voxels, 1), error).value_or(Model::pane()));
    }
    for (int i = 0; i < 81; i++) {
        Placed &thing = scene.things.emplace_back(Placed{dice.next(12), 1 + i % 9, 1 + i / 9, dice.next(60) - 24, dice.next(8)});
        if (i % 2 == 0) std::tie(thing.dx, thing.dy) = std::pair{dice.next(63) - 31, dice.next(63) - 31};
    }
    scene.changes = 1;
    return scene;
}

// The voxels of the first so many things of a scene.
std::set<Spot> voxels(const Scene &scene, std::size_t many) {
    std::set<Spot> all;
    for (std::size_t i = 0; i < many; i++) {
        const Placed &thing = scene.things[i];
        scene.models[static_cast<std::size_t>(thing.model)].each(0, thing.turn, [&](const Voxel &voxel) {
            all.insert({thing.x * kCellVoxels + thing.dx + voxel.x, thing.y * kCellVoxels + thing.dy + voxel.y, thing.z + voxel.z});
        });
    }
    return all;
}

// From where to where a line is in a voxel: nowhere if the second is less.
std::pair<double, double> within(const Spot &voxel, const Place &from, const Place &way) {
    double begins = -kNever;
    double ends = kNever;
    for (std::size_t i = 0; i < 3; i++) {
        const double one = (voxel[i] - from[i]) / way[i];
        const double other = (voxel[i] + 1 - from[i]) / way[i];
        begins = std::max(begins, std::min(one, other));
        ends = std::min(ends, std::max(one, other));
    }
    return {begins, ends};
}

// How far a line from a place goes until it is well in one of some voxels.
double until(const std::set<Spot> &voxels, const Place &from, const Place &way) {
    double far = kNever;
    for (const Spot &voxel : voxels) {
        const auto [begins, ends] = within(voxel, from, way);
        if (ends - begins > 0.02 && ends > 0) far = std::min(far, std::max(0.0, begins));
    }
    return far;
}

Place along(const Place &from, const Place &way, double far) { return {from[0] + way[0] * far, from[1] + way[1] * far, from[2] + way[2] * far}; }

// A way as long as a voxel, from a place to one of some voxels, or hardly past it; now and
// then along the grid.
Place someWay(Dice &dice, const Place &from, const std::set<Spot> &voxels) {
    const Spot &voxel = *std::next(voxels.begin(), dice.next(static_cast<int>(voxels.size())));
    Place way{};
    double sum = 0;
    while (sum == 0) {
        for (std::size_t i = 0; i < 3; i++) {
            way[i] = dice.next(12) == 0 ? 0 : voxel[i] + dice.near(2) - 0.5 - from[i];
            sum += way[i] * way[i];
        }
    }
    for (double &part : way) part = std::max(std::abs(part / std::sqrt(sum)), 1e-6) * (part < 0 ? -1 : 1);
    return way;
}

// A picture of a scene, and what is where in it.
struct Sight {
    static constexpr int kWide = 160;
    static constexpr int kHigh = 100;
    std::vector<std::uint32_t> pixels;

    std::array<int, 3> at(int right, int down) const {
        const std::uint32_t pixel = pixels[static_cast<std::size_t>((kHigh / 2 + down) * kWide + kWide / 2 + right)];
        return {static_cast<int>(pixel >> 16 & 255), static_cast<int>(pixel >> 8 & 255), static_cast<int>(pixel & 255)};
    }
};
Sight sight(Tracer &tracer, const Scene &scene, long tick = 0) {
    tracer.paint(scene, Sight::kWide, Sight::kHigh, tick);
    const Picture picture = tracer.picture();
    return {picture.pixels()};
}
Sight anew(const Scene &scene, long tick = 0) {
    Tracer fresh;
    return sight(fresh, scene, tick);
}

// An eye so far from the middle of the cell 4, 4, so high, that looks back at that; the
// picture is as high there as it is far off.
Eye about(double turn, double far, double z) {
    return {(4.5 * kCellVoxels) - std::cos(turn) * far, (4.5 * kCellVoxels) - std::sin(turn) * far, z, turn, 0, 2 * std::atan(0.5)};
}

}  // namespace

// A line ends at the first voxel in its way, at the side by which it gets in, from wherever
// it comes; as long as none is near it goes on at once.
TEST(Lines) {
    Dice dice;
    Crew crew;
    Volume volume;
    int met = 0;
    double cleared = 0;
    for (int round = 0; round < 12; round++) {
        Scene scene = strewn(dice);
        scene.set = static_cast<std::uint64_t>(round + 1);
        // (Once in a while a part of it is beyond the window.)
        const Point middle = round % 3 == 2 ? Point{dice.next(8) - 31, dice.next(8) + 32} : Point{dice.next(9), dice.next(9)};
        volume.fill(scene, middle, 0, crew);
        const Point corner = volume.corner();
        const int wide = Volume::kWide * kCellVoxels;
        std::set<Spot> all = voxels(scene, scene.things.size());
        std::erase_if(all, [&](const Spot &voxel) { return !Area{corner.x * kCellVoxels, corner.y * kCellVoxels, wide, wide}.has({voxel[0], voxel[1]}); });
        for (int i = 0; i < 24; i++) {
            Place from{};
            do {
                from = {dice.near(500) - 100, dice.near(500) - 100, dice.near(160) - 40};
            } while (all.contains({static_cast<int>(std::floor(from[0])), static_cast<int>(std::floor(from[1])), static_cast<int>(std::floor(from[2]))}));
            const std::array<float, 3> start{static_cast<float>(from[0] - corner.x * kCellVoxels), static_cast<float>(from[1] - corner.y * kCellVoxels), static_cast<float>(from[2] + Volume::kDown)};
            std::array<Place, Volume::kLines> way;
            std::array<Volume::Ways, 3> ways;
            for (std::size_t line = 0; line < way.size(); line++) {
                way[line] = someWay(dice, from, all);
                for (std::size_t j = 0; j < 3; j++) ways[j][line] = static_cast<float>(way[line][j]);
            }
            std::array<std::optional<Volume::Hit>, Volume::kLines> hits;
            volume.along(start, ways, 0, [&](std::size_t line, const Volume::Hit &hit) {
                hits[line] = hit;
                return true;
            });
            for (std::size_t line = 0; line < way.size(); line++) {
                const double nearest = until(all, from, way[line]);
                CHECK(hits[line] || nearest == kNever);
                if (!hits[line]) continue;
                met++;
                const Volume::Hit &hit = *hits[line];
                const Spot voxel{hit.x + corner.x * kCellVoxels, hit.y + corner.y * kCellVoxels, hit.z - Volume::kDown};
                CHECK(all.contains(voxel) && hit.far < nearest + 0.01 && volume.solid(hit.x, hit.y, hit.z));
                // It is on the side that it is said to be, and goes into it.
                const Place at = along(from, way[line], hit.far);
                const std::size_t by = hit.face % 3 == 0 ? 2 : hit.face % 3 == 1 ? 1
                                                                                 : 0;
                const bool looksUp = hit.face < 3;
                CHECK(std::abs(at[by] - voxel[by] - (looksUp ? 1 : 0)) < 0.01 && (way[line][by] < 0) == looksUp);
                for (std::size_t j = 0; j < 3; j++) CHECK(at[j] > voxel[j] - 0.01 && at[j] < voxel[j] + 1.01);
            }
            const float far = volume.clear(start, {ways[0][0], ways[1][0], ways[2][0]}, 300);
            cleared += far;
            for (double part = 0; part < far; part += 7) {
                const Place at = along(from, way[0], part);
                CHECK(std::none_of(all.begin(), all.end(), [&](const Spot &voxel) {
                    return std::abs(at[0] - voxel[0] - 0.5) < 4.49 && std::abs(at[1] - voxel[1] - 0.5) < 4.49 && std::abs(at[2] - voxel[2] - 0.5) < 4.49;
                }));
            }
        }
    }
    CHECK(met > 800 && met < 2000 && cleared > 20000);

    // What is closed in on all sides is as solid as those, and glass is not.
    Scene scene;
    std::string error;
    std::vector<std::uint32_t> shell;
    for (std::uint32_t i = 0; i < 1000; i++) {
        const std::uint32_t x = i % 10, y = i / 10 % 10, z = i / 100;
        if (x % 9 == 0 || y % 9 == 0 || z % 9 == 0) shell.push_back(x | y << 8 | z << 16);
    }
    for (const bool glass : {false, true}) {
        scene.models = {Model::read(voxFile(kCellVoxels, shell, 1, glass), error).value_or(Model::pane())};
        scene.things = {{0, 0, 0}};
        scene.set += 100;
        volume.fill(scene, {0, 0}, 0, crew);
        const int middle = Volume::kWide / 2 * kCellVoxels;
        CHECK(volume.solid(middle, middle, Volume::kDown) != glass && volume.solid(middle + 5, middle + 5, Volume::kDown + 5) != glass);
        CHECK(!volume.solid(middle + 10, middle, Volume::kDown) && !volume.solid(middle, middle, Volume::kDown - 1) && !volume.solid(-1, 0, 0) && !volume.solid(0, 0, 1 << 20));
        CHECK(volume.cube(Volume::kWide / 2, Volume::kWide / 2, 1)->clear == glass);
    }
}

// What an eye sees is where it looks: on its right hand is what is on the right of the
// picture, what is higher is higher there, and what is twice as far is half as large.
TEST(Eyes) {
    Scene scene;
    scene.models = {Pool::made({{12, 8, 0, 8}})};
    scene.things = {{0, 4, 4}};
    Tracer tracer;
    Scene empty;
    empty.eye = Eye{};
    const std::array<int, 3> nothing = anew(empty).at(0, 0);
    // The box in which the cube is seen: from the middle right, down, and how wide and high.
    auto box = [&](const Eye &eye) {
        scene.eye = eye;
        const Sight seen = sight(tracer, scene);
        std::array<int, 4> box{1000, 1000, -1000, -1000};
        for (int i = 0; i < Sight::kWide * Sight::kHigh; i++) {
            const int right = i % Sight::kWide - Sight::kWide / 2, down = i / Sight::kWide - Sight::kHigh / 2;
            if (seen.at(right, down) == nothing) continue;
            box = {std::min(box[0], right), std::min(box[1], down), std::max(box[2], right + 1), std::max(box[3], down + 1)};
        }
        return std::array{(box[0] + box[2]) / 2.0, (box[1] + box[3]) / 2.0, static_cast<double>(box[2] - box[0]), static_cast<double>(box[3] - box[1])};
    };
    auto like = [](const std::array<double, 4> &box, const std::array<double, 4> &other) {
        for (std::size_t i = 0; i < 4; i++) {
            if (std::abs(box[i] - other[i]) > 1) return false;
        }
        return true;
    };
    for (int quarter = 0; quarter < 4; quarter++) {
        // (Its nearest side is 4 voxels before its middle; 40 before the eye, 100 pixels are 40 voxels.)
        const double turn = quarter * kQuarter;
        const Eye eye = about(turn, 44, 4);
        CHECK(like(box(eye), {0, 0, 20, 20}) && like(box(about(turn, 84, 4)), {0, 0, 10, 10}));
        Eye left = eye;
        left.x += std::sin(turn) * 12;
        left.y -= std::cos(turn) * 12;
        CHECK(box(left)[0] > 22);
        Eye low = eye;
        low.z -= 12;
        CHECK(box(low)[1] < -22);
        low.up = std::atan(12 / 44.0);
        CHECK(std::abs(box(low)[1]) < 2);
        // In the light of no lamp each side has a tone of its own.
        scene.eye = eye;
        const Tone own{200, 100, 50};
        const int face = std::array{kFromX, kFromY, kToX, kToY}[static_cast<std::size_t>(quarter)];
        CHECK(sight(tracer, scene).at(0, 0) == lit(own, kSolid, face, {{256, 256, 256}, 256, 0, 255}));
        for (const bool above : {false, true}) {
            scene.eye = Eye{4.5 * kCellVoxels, 4.5 * kCellVoxels, above ? 60.0 : -30.0, turn, above ? -kQuarter : kQuarter, 1};
            CHECK(sight(tracer, scene).at(0, 0) == lit(own, kSolid, above ? kTop : kBottom, {{256, 256, 256}, 256, above ? 1 : 0, 255}));
        }
    }
}

// The light is the same as in the picture from afar, on every voxel of the ground: as bright as
// its cell, softer by what stands about, and in the shade of what is before a lamp.
TEST(Alike) {
    Pool pool;
    Dice dice;
    pool.scene.opaque = Field{9, 9};
    pool.scene.light = {9, 9};
    for (auto &light : pool.scene.light.all()) light = {0.5F + static_cast<float>(dice.next(50)) / 100, 0.5F + static_cast<float>(dice.next(50)) / 100, 0.5F + static_cast<float>(dice.next(50)) / 100};
    pool.scene.models[Pool::kPost].casts = true;
    for (const Point at : {Point{1, 4}, Point{6, 6}}) pool.scene.lamps.push_back(hung(pool.scene.opaque, {at, 7, {255, 220, 180}}));
    const Point post{3, 4}, block{5, 3};
    const Pool::Pixels afar = pool.shows({Pool::kFloor}, {{Pool::kPost, post.x, post.y}, {Pool::kBlock, block.x, block.y}});
    // From right over the middle x goes up and y to the right.
    constexpr int kHeight = 300;
    pool.scene.eye = Eye{4.5 * kCellVoxels, 4.5 * kCellVoxels, kHeight, 0, -kQuarter, 2 * std::atan(0.25)};
    const Sight seen = anew(pool.scene);
    std::set<int> tones;
    int many = 0;
    for (int i = 0; i < Sight::kWide * Sight::kHigh; i++) {
        const int right = i % Sight::kWide - Sight::kWide / 2, down = i / Sight::kWide - Sight::kHigh / 2;
        const double wide = kHeight / 2.0 / Sight::kHigh;
        const int x = static_cast<int>(std::floor(4.5 * kCellVoxels - (down + 0.5) * wide));
        const int y = static_cast<int>(std::floor(4.5 * kCellVoxels + (right + 0.5) * wide));
        // (Not what one of the two stands on, or before: from right above, too, that is a little more.)
        auto behind = [&](Point at, int aside) { return std::abs(x - y - (at.x - at.y) * kCellVoxels) < aside + 10 && x < at.x * kCellVoxels + 40 && y < at.y * kCellVoxels + 40; };
        if (behind(post, 4) || behind(block, 32)) continue;
        const Point at{2 * (x - y), x + y - 9 * kCellVoxels};
        if (std::abs(at.x) >= Pool::kWide / 2 || std::abs(at.y) >= Pool::kMiddle) continue;
        CHECK(Pool::red(afar, at) == seen.at(right, down)[0]);
        tones.insert(seen.at(right, down)[0]);
        many++;
    }
    CHECK(many > 6000 && tones.size() > 20);

    // A side that looks to a lamp is brighter than the one that looks away.
    pool.scene.light = {0, 0};
    for (int quarter = 0; quarter < 4; quarter++) {
        const Point way = std::array{Point{1, 0}, Point{0, 1}, Point{-1, 0}, Point{0, -1}}[static_cast<std::size_t>(quarter)];
        pool.scene.lamps = {hung(pool.scene.opaque, {Point{4, 4} - way - way, 7, {255, 255, 255}})};
        pool.shows({Pool::kFloor}, {{Pool::kBlock, 4, 4}});
        auto side = [&](int turn) {
            pool.scene.eye = about(turn * kQuarter, 60, 12);
            return anew(pool.scene).at(0, 0)[0];
        };
        CHECK(side(quarter) * 7 > side(quarter + 2) * 10);
    }
}

// Glass shows what is behind it, as much through a thick one as through a thin one.
TEST(Glass) {
    Scene scene;
    scene.models = {Pool::made({{0, 32, 0, 24}}, false, "\x20\xc0\x40\xff"), Pool::made({{0, 32, 0, 24}}, true), Pool::made({{0, 1, 0, 1}}, true)};
    for (std::uint32_t y = 0; y < 32; y++) {
        // (A thin one that is as high and as wide, all of it at the nearest side.)
        scene.models[2] = y == 0 ? Pool::made({{0, 32, 0, 24}}, true) : scene.models[2];
    }
    Rows edge(static_cast<std::size_t>(kCellVoxels * kMostHigh), 1U);
    scene.models[2] = scene.models[1].part(edge);
    scene.eye = about(0, 80, 12);
    const Placed wall{0, 5, 4}, thick{1, 4, 4}, thin{2, 4, 4};
    auto with = [&](const std::vector<Placed> &things) {
        scene.things = things;
        scene.changes++;
        return anew(scene).at(0, 0);
    };
    const auto nothing = with({}), plain = with({wall}), glass = with({thick}), both = with({thick, wall});
    CHECK(with({thin, wall}) == both && with({thin}) == glass && glass != nothing);
    for (std::size_t c = 0; c < 3; c++) CHECK(std::abs(both[c] - glass[c] - (plain[c] - nothing[c]) * (256 - kVeil) / 256) <= 2);
}

// What is kept from picture to picture is as if it were all found anew, whatever changes,
// and the same wherever on the level it is.
TEST(Kept) {
    Dice dice;
    Scene scene = strewn(dice);
    const std::size_t strewnThings = scene.things.size();
    scene.models.push_back(Pool::made({{0, 32, 11, 12}}));
    scene.models.push_back(Pool::made({{10, 10, 0, 26}}));
    scene.models.push_back(Pool::made({{0, 32, 20, 21}}, true));
    scene.models.push_back(Pool::made({{0, 32, 0, 40}}));
    for (Model &model : scene.models) model.casts = true;
    for (int i = 0; i < 400; i++) scene.things.push_back({12, 1 + i % 20, 1 + i / 20, -12});
    for (int i = 0; i < 20; i++) scene.things.push_back({i == 9 ? 14 : 15, 1 + i, 9, -12});
    scene.things.push_back({13, 4, 4});
    scene.opaque = Field{22, 22};
    for (int i = 1; i < 21; i++) scene.opaque.at(i, 9) = i == 10 ? 0 : 1;
    scene.light = {22, 22, {0.9F, 0.8F, 0.7F}};
    scene.lamps = {hung(scene.opaque, {{5, 2}, 6, {255, 200, 150}}), hung(scene.opaque, {{2, 7}, 4, {150, 200, 255}})};
    scene.eye = Eye{144, 20, 40, 1.25, -0.25, 1};
    // All of it, so many cells on.
    auto moved = [](Scene scene, Point by) {
        for (Placed &thing : scene.things) std::tie(thing.x, thing.y) = std::pair{thing.x + by.x, thing.y + by.y};
        for (Lamp &lamp : scene.lamps) lamp = {{lamp.light.at + by, lamp.light.radius, lamp.light.color}, lamp.x + by.x * kCellVoxels, lamp.y + by.y * kCellVoxels};
        scene.eye->x += by.x * kCellVoxels;
        scene.eye->y += by.y * kCellVoxels;
        auto on = [&](const auto &cells) {
            std::decay_t<decltype(cells)> all{cells.width() + by.x, cells.height() + by.y};
            for (Point at : cells.area()) all.at(at + by) = cells.at(at);
            return all;
        };
        scene.light = on(scene.light);
        scene.opaque = on(scene.opaque);
        return scene;
    };
    Tracer kept, elsewhere;
    std::set<std::vector<std::uint32_t>> all;
    for (int i = 0; i < 60; i++) {
        Placed &goes = scene.things.back();
        goes.dx += 3;
        if (goes.dx > 15) std::tie(goes.x, goes.dx) = std::pair{goes.x % 8 + 1, goes.dx - 32};
        goes.turn = i / 5 % 4;
        goes.look = std::array{Look::kLit, Look::kStruck, Look::kFelt, Look::kMemory}[static_cast<std::size_t>(i / 7 % 4)];
        scene.eye->x += dice.next(25) - 8;
        scene.eye->y += dice.next(17) - 8;
        scene.eye->turn += dice.next(9) / 16.0 - 0.25;
        if (i % 4 == 1) scene.things[static_cast<std::size_t>(dice.next(static_cast<int>(strewnThings)))].z += 2;
        if (i % 5 == 2) scene.lamps[0] = hung(scene.opaque, {{5 + i % 3, 2 + i % 4}, 6, {255, 200, 150}});
        if (i % 6 == 3) scene.light.at(dice.next(9), dice.next(9)) = {0.3F, 0.5F, 1};
        if (i % 11 == 4) scene.dark = {static_cast<std::uint8_t>(90 + i), 150, 188};
        if (i % 13 == 5) scene.opaque.at(3 + i / 13, 9) = 0;
        if (i == 40) {
            std::swap(scene.models[13], scene.models[3]);
            scene.set++;
        }
        scene.changes++;
        const Sight seen = sight(kept, scene);
        CHECK(!kept.paint(scene, Sight::kWide, Sight::kHigh, 0));
        CHECK(seen.pixels == anew(scene).pixels);
        CHECK(seen.pixels == sight(elsewhere, moved(scene, {1 + i % 7, 90 - i})).pixels);
        all.insert(seen.pixels);
    }
    CHECK(all.size() == 60);
}

// A body fits where no voxel of what is settled is in its way, and a line goes on until it is
// in one.
TEST(Bodies) {
    Dice dice;
    Ground ground;
    int fitted = 0;
    int stopped = 0;
    for (int round = 0; round < 8; round++) {
        Scene scene = strewn(dice);
        scene.set = static_cast<std::uint64_t>(round / 2);
        for (const std::size_t settled : {scene.things.size() / 2, scene.things.size()}) {
            scene.settled = settled;
            scene.changes++;
            ground.lay(scene);
            const std::set<Spot> all = voxels(scene, settled);
            for (int i = 0; i < 400; i++) {
                const Spot &near = *std::next(all.begin(), dice.next(static_cast<int>(all.size())));
                const Spot at{near[0] + 2 - dice.next(20), near[1] + 2 - dice.next(20), near[2] + 2 - dice.next(36)};
                const int wide = 1 + dice.next(14), high = 1 + dice.next(30);
                const bool fits = std::none_of(all.begin(), all.end(), [&](const Spot &voxel) {
                    return voxel[0] >= at[0] && voxel[0] < at[0] + wide && voxel[1] >= at[1] && voxel[1] < at[1] + wide && voxel[2] >= at[2] && voxel[2] < at[2] + high;
                });
                CHECK(ground.fits(at[0], at[1], at[2], wide, high) == fits);
                fitted += fits ? 1 : 0;
            }
            for (int i = 0; i < 100; i++) {
                const Place from{dice.near(330), dice.near(330), dice.near(60) - 20};
                const Place way = someWay(dice, from, all);
                const double far = 20 + dice.near(200);
                const double free = ground.free(from, along(from, way, far)) * far;
                const Place at = along(from, way, free + 0.001);
                CHECK(free < until(all, from, way) + 0.01 && (free >= far || all.contains({static_cast<int>(std::floor(at[0])), static_cast<int>(std::floor(at[1])), static_cast<int>(std::floor(at[2]))})));
                stopped += free < far ? 1 : 0;
            }
        }
    }
    CHECK(fitted > 2000 && fitted < 5000 && stopped > 200 && stopped < 1400);

    // What moves is in nobody's way, and what is closed in on all sides is.
    std::string error;
    Scene scene;
    scene.models = {Model::read(voxFile(kCellVoxels, {0}, 2), error).value_or(Model::pane()), Pool::made({{0, 12, 0, 12}})};
    scene.things = {{0, 1, 1}, {1, 2, 2}};
    scene.settled = 2;
    scene.changes = 1;
    scene.set = 99;
    ground.lay(scene);
    CHECK(ground.fits(32, 32, 0, 1, 1) && !ground.fits(64 + 5, 64 + 5, 5, 1, 1) && ground.fits(64 + 12, 64, 0, 1, 1));
}
