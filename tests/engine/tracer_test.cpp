// What an eye among the voxels of a scene sees, and what a body there meets.
#include "voxel/tracer.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <numbers>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "core/cells.hpp"
#include "core/crew.hpp"
#include "core/grid.hpp"
#include "script/script.hpp"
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

using Where = std::array<int, 3>;  // A voxel, from the corner of the level and the ground.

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

// A box of 10 voxels each way with nothing in it.
Model shell(bool glass) {
    std::string error;
    std::vector<std::uint32_t> voxels;
    for (std::uint32_t i = 0; i < 1000; i++) {
        const std::uint32_t x = i % 10, y = i / 10 % 10, z = i / 100;
        if (x % 9 == 0 || y % 9 == 0 || z % 9 == 0) voxels.push_back(x | y << 8 | z << 16);
    }
    return Model::read(voxFile(kCellVoxels, voxels, 1, glass), error).value_or(Model::pane());
}

// A cube of 4 voxels for a tick, and then of 8 for three.
Model moving() {
    std::ifstream in(scripts / "cube.vox", std::ios::binary);
    std::stringstream cube;
    cube << in.rdbuf();
    std::string error;
    return Model::read(cube.str(), error).value_or(Model::pane());
}

// The voxels of the first so many things of a scene.
std::set<Where> voxels(const Scene &scene, std::size_t many) {
    std::set<Where> all;
    for (std::size_t i = 0; i < many; i++) {
        const Placed &thing = scene.things[i];
        scene.models[static_cast<std::size_t>(thing.model)].each(0, thing.turn, [&](const Voxel &voxel) {
            all.insert({thing.x * kCellVoxels + thing.dx + voxel.x, thing.y * kCellVoxels + thing.dy + voxel.y, thing.z + voxel.z});
        });
    }
    return all;
}

// From where to where a line is in a voxel: nowhere if the second is less.
std::pair<double, double> within(const Where &voxel, const Place &from, const Place &way) {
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
double until(const std::set<Where> &voxels, const Place &from, const Place &way) {
    double far = kNever;
    for (const Where &voxel : voxels) {
        const auto [begins, ends] = within(voxel, from, way);
        if (ends - begins > 0.02 && ends > 0) far = std::min(far, std::max(0.0, begins));
    }
    return far;
}

Place along(const Place &from, const Place &way, double far) { return {from[0] + way[0] * far, from[1] + way[1] * far, from[2] + way[2] * far}; }

// A way as long as a voxel, from a place to one of some voxels, or hardly past it; now and
// then along the grid.
Place someWay(Dice &dice, const Place &from, const std::set<Where> &voxels) {
    const Where &voxel = *std::next(voxels.begin(), dice.next(static_cast<int>(voxels.size())));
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
        std::set<Where> all = voxels(scene, scene.things.size());
        std::erase_if(all, [&](const Where &voxel) { return !Area{corner.x * kCellVoxels, corner.y * kCellVoxels, wide, wide}.has({voxel[0], voxel[1]}); });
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
                const Where voxel{hit.x + corner.x * kCellVoxels, hit.y + corner.y * kCellVoxels, hit.z - Volume::kDown};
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
                CHECK(std::none_of(all.begin(), all.end(), [&](const Where &voxel) {
                    return std::abs(at[0] - voxel[0] - 0.5) < 4.49 && std::abs(at[1] - voxel[1] - 0.5) < 4.49 && std::abs(at[2] - voxel[2] - 0.5) < 4.49;
                }));
            }
        }
    }
    CHECK(met > 800 && met < 2000 && cleared > 20000);

    // What is closed in on all sides is as solid as those, and glass is not.
    Scene scene;
    for (const bool glass : {false, true}) {
        scene.models = {shell(glass)};
        scene.things = {{0, 0, 0}};
        scene.set += 100;
        volume.fill(scene, {0, 0}, 0, crew);
        const int middle = Volume::kWide / 2 * kCellVoxels;
        CHECK(volume.solid(middle, middle, Volume::kDown) != glass && volume.solid(middle + 5, middle + 5, Volume::kDown + 5) != glass);
        CHECK(!volume.solid(middle + 10, middle, Volume::kDown) && !volume.solid(middle, middle, Volume::kDown - 1) && !volume.solid(-1, 0, 0) && !volume.solid(0, 0, 1 << 20));
        CHECK(volume.cube(Volume::kWide / 2, Volume::kWide / 2, 1)->clear == glass);
    }
}

// What is there of a thing is what shows of it at that time, and of a part no more than that,
// as solid as in the whole, however it is turned.
TEST(Shapes) {
    Crew crew;
    Volume volume;
    Scene scene;
    constexpr int kWide = 5;
    scene.models = {shell(false).part(Rows(static_cast<std::size_t>(kCellVoxels * kMostHigh), (1U << kWide) - 1)), moving()};
    // How many voxels of the cell in the middle are solid, and how many are to be seen.
    auto count = [&](long tick) {
        volume.fill(scene, {0, 0}, tick, crew);
        std::pair<int, int> all;
        for (int story = 0; story < Volume::kStories; story++) {
            const Volume::Cube *cube = volume.cube(Volume::kWide / 2, Volume::kWide / 2, story);
            for (const std::uint64_t block : cube->solid) all.first += std::popcount(block);
            for (const std::uint64_t block : cube->shown) all.second += std::popcount(block);
        }
        return all;
    };
    for (int turn = 0; turn < 8; turn++) {
        scene.things = {{0, 0, 0, 0, turn}};
        CHECK(count(0) == std::pair(kWide * 100, kWide * 100 - (kWide - 1) * 64));
        const int middle = Volume::kWide / 2 * kCellVoxels;
        for (int x = 0; x < 10; x++) {
            const Voxel lies = turned(Voxel{static_cast<std::uint8_t>(x), 4, 4}, turn);
            CHECK(volume.solid(middle + lies.x, middle + lies.y, Volume::kDown + lies.z) == (x < kWide));
        }
    }
    scene.things = {{1, 0, 0}};
    for (const long tick : {0L, 1L, 3L, 4L}) CHECK(count(tick).first == (tick % 4 == 0 ? 64 : 512));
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

// What shows in a picture is what a wider one shows there. (But for a voxel now and then that a
// line only grazes.)
TEST(Framed) {
    Dice dice;
    const Scene level = strewn(dice);
    Tracer tracer, other;
    for (int margin = 1; margin < 10; margin++) {
        Scene scene = level;
        // (From far off, where its lines are well apart, and from among them.)
        const double turn = dice.near(6), far = 50 * margin, z = 10 + dice.near(50);
        scene.eye = Eye{5.5 * kCellVoxels - std::cos(turn) * far, 5.5 * kCellVoxels - std::sin(turn) * far, z, turn, -std::atan(z / far), 1};
        const std::vector<std::uint32_t> seen = sight(tracer, scene).pixels;
        const int high = Sight::kHigh + 2 * margin;
        scene.eye->high = 2 * std::atan(std::tan(0.5) * high / Sight::kHigh);
        other.paint(scene, Sight::kWide + 2 * margin, high, 0);
        const std::vector<std::uint32_t> wider = inside(other.picture(), margin);
        int others = 0;
        for (std::size_t i = 0; i < seen.size(); i++) others += seen[i] != wider[i] ? 1 : 0;
        CHECK(others < 4);
    }
}

// The light is the same as in the picture from afar, on the top of every voxel: as bright as its
// cell, softer by what stands about, in the shade of what is before a lamp, and glinting at edges.
TEST(Alike) {
    Pool pool;
    Dice dice;
    pool.scene.opaque = Field{9, 9};
    pool.scene.light = {9, 9};
    for (auto &light : pool.scene.light.all()) light = {0.5F + static_cast<float>(dice.next(50)) / 100, 0.5F + static_cast<float>(dice.next(50)) / 100, 0.5F + static_cast<float>(dice.next(50)) / 100};
    pool.scene.models[Pool::kPost].casts = true;
    pool.scene.models[Pool::kTable].casts = true;
    // What stands there: on which cell, from which voxel of that on, how wide and how high. (One
    // that is only felt takes no light from anything.)
    struct Stands {
        int model;
        Point cell;
        int from, wide, high;
        Look look = Look::kLit;
    };
    const int pillar = static_cast<int>(pool.scene.models.size());
    pool.scene.models.push_back(Pool::made({{0, 32, 0, 32}}));
    const std::array<Stands, 6> all{{{Pool::kPost, {3, 4}, 14, 4, 24},
                                     {Pool::kTable, {4, 6}, 10, 12, 12},
                                     {pillar, {5, 3}, 0, kCellVoxels, 32},
                                     {Pool::kBlock, {6, 4}, 0, kCellVoxels, 24, Look::kMemory},
                                     {Pool::kPost, {5, 5}, 14, 4, 24, Look::kFelt},
                                     {Pool::kBlock, {3, 2}, 0, kCellVoxels, 24, Look::kFelt}}};
    std::vector<Placed> things;
    for (const Stands &one : all) things.push_back({one.model, one.cell.x, one.cell.y, 0, 0, 0, one.look});
    for (const Point at : {Point{1, 4}, Point{6, 6}, Point{3, 4}}) pool.scene.lamps.push_back(hung(pool.scene.opaque, {at, 7, {255, 220, 180}}));
    const Pool::Pixels afar = pool.shows({Pool::kFloor}, things);
    // From right over the middle x goes up and y to the right.
    constexpr int kHeight = 300;
    constexpr double kMiddle = 4.5 * kCellVoxels;
    pool.scene.eye = Eye{kMiddle, kMiddle, kHeight, 0, -kQuarter, 2 * std::atan(0.25)};
    const Sight seen = anew(pool.scene);
    std::set<int> tones;
    std::array<int, 7> many{};
    for (int i = 0; i < Sight::kWide * Sight::kHigh; i++) {
        const int right = i % Sight::kWide - Sight::kWide / 2, down = i / Sight::kWide - Sight::kHigh / 2;
        // The voxel in which the line of this pixel is at a height.
        auto at = [&](int z) {
            const double wide = (kHeight - z) / 2.0 / Sight::kHigh;
            return Point{static_cast<int>(std::floor(kMiddle - (down + 0.5) * wide)), static_cast<int>(std::floor(kMiddle + (right + 0.5) * wide))};
        };
        // The top of one of them, but for the upper edges, which shine there by themselves, and where
        // it ends with its cell; or the ground, where none hides that from there or from here.
        std::size_t which = 0;
        bool hidden = false;
        for (std::size_t j = 0; j < all.size(); j++) {
            const Stands &one = all.at(j);
            const Point top = at(one.high), ground = at(0);
            const Point first{one.cell.x * kCellVoxels + one.from, one.cell.y * kCellVoxels + one.from};
            if (Area{first.x + 1, first.y + 1, std::min(one.wide, kCellVoxels - 1) - 1, std::min(one.wide, kCellVoxels - 1) - 1}.has(top)) which = j + 1;
            hidden = hidden || (std::abs(ground.x - ground.y - first.x + first.y) < one.wide + 8 && ground.x < first.x + one.wide + 8 && ground.y < first.y + one.wide + 8);
            for (int z = 0; z < one.high; z++) hidden = hidden || Area{first.x, first.y, one.wide, one.wide}.has(at(z));
        }
        if (which == 0 ? hidden : all.at(which - 1).look == Look::kFelt) continue;
        const int high = which == 0 ? 0 : all.at(which - 1).high;
        const Point voxel = at(high);
        const Point shows{2 * (voxel.x - voxel.y), voxel.x + voxel.y - 9 * kCellVoxels - 2 * high};
        if (std::abs(shows.x) >= Pool::kWide / 2 || std::abs(shows.y) >= Pool::kMiddle) continue;
        // (There whoever stands on a cell is lit as the middle of that is.)
        CHECK(std::abs(Pool::red(afar, shows) - seen.at(right, down)[0]) < (which == 0 ? 1 : 3));
        tones.insert(seen.at(right, down)[0]);
        many.at(which)++;
    }
    CHECK(many[0] > 4000 && many[1] > 3 && many[2] > 50 && many[3] > 400 && many[4] > 100 && tones.size() > 20);

    // A side that looks to a lamp is brighter than the one that looks away, and right under
    // one each is as bright as if there were none.
    pool.scene.light = {0, 0};
    auto side = [&](int turn, const std::vector<Point> &lamps, std::vector<Placed> things) {
        pool.scene.lamps.clear();
        for (const Point at : lamps) pool.scene.lamps.push_back(hung(pool.scene.opaque, {at, 7, {255, 255, 255}}));
        pool.shows({Pool::kFloor}, things);
        pool.scene.eye = about(turn * kQuarter, 60, things[0].z + 12);
        return anew(pool.scene).at(0, 0)[0];
    };
    const int shelf = static_cast<int>(pool.scene.models.size());
    for (const int bottom : {26, 8}) {
        pool.scene.models.push_back(Pool::made({{0, 32, static_cast<std::uint32_t>(bottom), static_cast<std::uint32_t>(bottom) * 3 / 2}}));
        pool.scene.models.back().casts = true;
    }
    const Placed block{Pool::kBlock, 4, 4}, post{Pool::kPost, 4, 4}, sunk{Pool::kBlock, 4, 4, -24};
    for (int quarter = 0; quarter < 4; quarter++) {
        const Point way = std::array{Point{1, 0}, Point{0, 1}, Point{-1, 0}, Point{0, -1}}[static_cast<std::size_t>(quarter)];
        const Point lamp = Point{4, 4} - way - way;
        CHECK(side(quarter, {lamp}, {block}) * 7 > side(quarter + 2, {lamp}, {block}) * 10);
        CHECK(side(quarter, {{4, 4}}, {post}) == side(quarter, {}, {post}));
        // Into the ground light comes from right over it, to all sides alike.
        CHECK(side(quarter, {lamp}, {sunk}) == side(quarter + 2, {lamp}, {sunk}));
        // In the shade of a shelf a side that looks to the lamp is as dark as one that looks away.
        const std::vector<Placed> shaded{block, {shelf, lamp.x, lamp.y}};
        CHECK(std::abs(side(quarter, {lamp - way}, shaded) - side(quarter + 2, {lamp - way}, shaded)) < 2);
    }
    // The ground under one is in its shade.
    auto under = [&](bool casts) {
        pool.scene.models.back().casts = casts;
        pool.scene.lamps = {hung(pool.scene.opaque, {{2, 4}, 7, {255, 255, 255}})};
        pool.shows({Pool::kFloor}, {{shelf + 1, 4, 4}});
        pool.scene.eye = about(kQuarter, 60, 6);
        pool.scene.eye->up = -std::atan(0.1);
        return anew(pool.scene).at(0, 0)[0];
    };
    CHECK(under(true) * 10 < under(false) * 8);
}

// Glass shows what is behind it, as much through a thick one as through a thin one.
TEST(Glass) {
    Scene scene;
    scene.models = {Pool::made({{0, 32, 0, 24}}, false, "\x20\xc0\x40\xff"), Pool::made({{0, 32, 0, 24}}, true)};
    scene.models.push_back(scene.models[1].part(Rows(static_cast<std::size_t>(kCellVoxels * kMostHigh), 1U)));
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

// A picture is painted anew for whatever makes it another, be it the only thing that does, and
// for nothing else.
TEST(Anew) {
    Scene scene;
    scene.models = {Pool::made({{0, 32, 0, 24}}), moving()};
    scene.things = {{1, 4, 4}, {0, 4, 4, -24}, {0, 5, 5, 0, 0, 0, Look::kMemory}};
    scene.eye = about(0, 80, 12);
    Tracer kept;
    auto painted = [&](long tick, int wide = Sight::kWide) {
        Tracer fresh;
        const bool is = kept.paint(scene, wide, Sight::kHigh, tick);
        fresh.paint(scene, wide, Sight::kHigh, tick);
        CHECK(kept.picture().pixels() == fresh.picture().pixels());
        return is;
    };
    CHECK(painted(0) && !painted(0) && painted(0, Sight::kWide - 8) && painted(0));
    CHECK(painted(1) && !painted(3) && painted(4));
    scene.dark = {90, 150, 188};
    scene.changes++;
    CHECK(painted(4) && !painted(4));
    scene.things.pop_back();
    scene.changes++;
    CHECK(painted(4) && !painted(4));
    scene.things.clear();
    scene.changes++;
    CHECK(painted(4) && !painted(4));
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
    for (std::size_t i = 0; i < strewnThings; i += 5) scene.things[i].look = Look::kMemory;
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
        scene.lamps[1].x += 1;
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
        // (It is no other picture where something has changed, but nothing that shows.)
        scene.changes++;
        CHECK(!kept.paint(scene, Sight::kWide, Sight::kHigh, 0));
        CHECK(seen.pixels == anew(scene).pixels);
        CHECK(seen.pixels == sight(elsewhere, moved(scene, {1 + i % 7, 90 - i})).pixels);
        all.insert(seen.pixels);
    }
    CHECK(all.size() == 60);

    // A shade ends somewhere else as soon as its lamp moves, by however little.
    Pool pool;
    pool.scene.models[Pool::kPost].casts = true;
    pool.scene.opaque = Field{9, 9};
    pool.scene.lamps = {hung(pool.scene.opaque, {{2, 4}, 7, {255, 255, 255}})};
    pool.shows({Pool::kFloor}, {{Pool::kPost, 4, 4}});
    pool.scene.eye = Eye{170.5, 144.5, 100, 0, -kQuarter, 0.5};
    auto ground = [&](Tracer &tracer, double lamp) {
        pool.scene.lamps[0].y = lamp;
        pool.scene.changes++;
        return sight(tracer, pool.scene).at(0, 0)[0];
    };
    double dark = 144, lit = 160;
    const int least = (ground(kept, dark) + ground(elsewhere, lit)) / 2;
    while (lit - dark > 1e-5) {
        Tracer fresh;
        const double between = (dark + lit) / 2;
        (ground(fresh, between) < least ? dark : lit) = between;
    }
    CHECK(ground(kept, dark) < least && ground(kept, lit) > least);
    // So it does for as long as anything casts it.
    for (int i = 0; i < 400; i++) CHECK((ground(kept, i % 2 == 0 ? dark : lit) < least) == (i % 2 == 0));
}

// A body fits where no voxel of what lies on the level is in its way, and a line goes on until
// it is in one. What is put there besides is in nobody's.
TEST(Bodies) {
    Dice dice;
    int fitted = 0;
    int stopped = 0;
    for (int round = 0; round < 8; round++) {
        Ground ground;
        Scene scene = strewn(dice);
        scene.put = scene.things;
        scene.piles = {10, 10};
        for (std::size_t i = 0; i < scene.things.size(); i++) {
            Placed &thing = scene.things[i];
            thing.dx = thing.dy = 0;
            if (i % 3 == 0) thing.x = 1 + dice.next(9);
        }
        // (Something else may come to lie there.)
        for (const std::size_t lie : {scene.things.size() / 2, scene.things.size()}) {
            scene.piles.fill({});
            for (std::size_t i = 0; i < lie; i++) scene.piles.at(scene.things[i].x, scene.things[i].y).push_back(scene.things[i]);
            const std::set<Where> all = voxels(scene, lie);
            for (int i = 0; i < 400; i++) {
                const Where &near = *std::next(all.begin(), dice.next(static_cast<int>(all.size())));
                const Where at{near[0] + 2 - dice.next(20), near[1] + 2 - dice.next(20), near[2] + 2 - dice.next(36)};
                const int wide = 1 + dice.next(14), high = 1 + dice.next(30);
                const bool fits = std::none_of(all.begin(), all.end(), [&](const Where &voxel) {
                    return voxel[0] >= at[0] && voxel[0] < at[0] + wide && voxel[1] >= at[1] && voxel[1] < at[1] + wide && voxel[2] >= at[2] && voxel[2] < at[2] + high;
                });
                CHECK(ground.fits(scene, at, wide, high) == fits);
                fitted += fits ? 1 : 0;
            }
            for (int i = 0; i < 100; i++) {
                const Place from{dice.near(330), dice.near(330), dice.near(60) - 20};
                const Place way = someWay(dice, from, all);
                const double far = 20 + dice.near(200);
                const double free = ground.free(scene, from, along(from, way, far)) * far;
                const Place at = along(from, way, free + 0.001);
                CHECK(free < until(all, from, way) + 0.01 && (free >= far || all.contains({static_cast<int>(std::floor(at[0])), static_cast<int>(std::floor(at[1])), static_cast<int>(std::floor(at[2]))})));
                stopped += free < far ? 1 : 0;
            }
        }
    }
    CHECK(fitted > 2000 && fitted < 5000 && stopped > 200 && stopped < 1400);

    // What moves is in nobody's way, and what is closed in on all sides is.
    std::string error;
    Ground ground;
    Scene scene;
    scene.models = {Model::read(voxFile(kCellVoxels, {0}, 2), error).value_or(Model::pane()), shell(false)};
    scene.piles = {3, 3};
    scene.piles.at({1, 1}) = {{0, 1, 1}};
    scene.piles.at({2, 2}) = {{1, 2, 2}};
    CHECK(ground.fits(scene, {32, 32, 0}, 1, 1) && !ground.fits(scene, {64 + 5, 64 + 5, 5}, 1, 1) && ground.fits(scene, {64 + 10, 64, 0}, 1, 1));
}

// A script asks for cells and for parts of them, of a body by its middle.
TEST(BodiesOfAScript) {
    const std::string main = R"(
import voxel;
var post = voxel.model("post.vox");
voxel.level(9, 9);
voxel.lay(4, 4, [[post, 2]]);
var fits = fun(x, y, z) { voxel.fits(4 + x / 32, 4 + y / 32, z, 4, 6) };
assert(not fits(0, 0, 2) and not fits(3, -3, 2) and not fits(-3, 3, 2) and fits(4, 0, 2) and fits(-4, 0, 2) and fits(0, 4, 2) and fits(0, -4, 2));
assert(not fits(0, 0, 25) and fits(0, 0, 26) and not fits(0, 0, -3) and fits(0, 0, -4));
var near = fun(one, other) { assert(-0.001 < one - other < 0.001, one); };
near(voxel.free(3, 4, 5, 5, 4, 5), 30 / 64);
near(voxel.free(4, 5, 5, 4, 3, 5), 30 / 64);
near(voxel.free(4, 4, 46, 4, 4, 6), 20 / 40);
assert(voxel.free(3, 4, 5, 5, 4.5, 5) == 1);
// Another level begins with nothing in the way.
voxel.level(9, 9);
assert(fits(0, 0, 2) and voxel.free(3, 4, 5, 5, 4, 5) == 1);
)";
    Grid grid;
    Script script(grid);
    script.setEcho(false);
    std::vector<std::uint32_t> post;
    for (std::uint32_t i = 0; i < 4 * 4 * 24; i++) post.push_back((14 + i % 4) | (14 + i / 4 % 4) << 8 | i / 16 << 16);
    script.setReader([&](const std::filesystem::path &path, std::string &out) {
        out = path == "main.nox" ? main : voxFile(kCellVoxels, post, 1);
        return true;
    });
    script.load("main.nox");
    CHECK(script.error().empty());
}
