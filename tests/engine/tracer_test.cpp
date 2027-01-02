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
#include <map>
#include <numbers>
#include <optional>
#include <ranges>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "core/cells.hpp"
#include "core/crew.hpp"
#include "core/grid.hpp"
#include "script/script.hpp"
#include "test.hpp"
#include "voxel/air.hpp"
#include "voxel/ground.hpp"
#include "voxel/rays.hpp"
#include "voxel/scene.hpp"
#include "voxel/tones.hpp"
#include "voxel/volume.hpp"
#include "voxel/waters.hpp"
#include "voxels.hpp"

using namespace lucerna;

namespace {

constexpr double kQuarter = std::numbers::pi / 2;
constexpr double kNever = std::numeric_limits<double>::infinity();

using Where = std::array<int, 3>;  // A voxel, from the corner of the level and a height of 0.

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

// Raises the cells of such a level, each by less than so many blocks, and all that is on it.
void raise(Scene &scene, Dice &dice, int most = 25) {
    scene.heights = {11, 11, 0};
    for (int &high : scene.heights.all()) high = dice.next(most) * kBlockVoxels;
    for (Placed &thing : scene.things) {
        thing.ground = scene.high({thing.x, thing.y});
        thing.z += thing.ground;
    }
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
double until(const std::set<Where> &voxels, const Place &from, const Place &way, double well = 0.02) {
    double far = kNever;
    for (const Where &voxel : voxels) {
        const auto [begins, ends] = within(voxel, from, way);
        if (ends - begins > well && ends > 0) far = std::min(far, std::max(0.0, begins));
    }
    return far;
}

// How far it goes until it is so deep under the ground of one of some cells, and which that is.
std::pair<double, Point> deep(const Scene &scene, const auto &cells, const Place &from, const Place &way, int under) {
    std::pair<double, Point> first{kNever, {}};
    for (const Point at : cells) {
        const double x = at.x * kCellVoxels, y = at.y * kCellVoxels;
        const auto [begins, ends] = Box{{x, y, -1e6}, {x + kCellVoxels, y + kCellVoxels, static_cast<double>(scene.high(at) - under)}}.crossed(from, way);
        if (begins < ends && begins < first.first) first = {begins, at};
    }
    return first;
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
constexpr double kMiddle = 4.5 * kCellVoxels;
Eye about(double turn, double far, double z) { return {kMiddle - std::cos(turn) * far, kMiddle - std::sin(turn) * far, z, turn, 0, 2 * std::atan(0.5)}; }
// The side of a voxel that looks back to an eye which looks so many quarters round.
int front(int quarter) { return std::array{kFromX, kFromY, kToX, kToY}[static_cast<std::size_t>(quarter)]; }
Point ahead(int quarter) { return std::array{Point{1, 0}, Point{0, 1}, Point{-1, 0}, Point{0, -1}}[static_cast<std::size_t>(quarter)]; }

// The way from an eye to what is at a pixel.
Place toward(const Eye &eye, int right, int down) {
    const double wide = 2 * std::tan(eye.high / 2) / Sight::kHigh;
    const double aside = (right + 0.5) * wide, above = -(down + 0.5) * wide;
    const double level = std::cos(eye.up) - std::sin(eye.up) * above;
    return {std::cos(eye.turn) * level - std::sin(eye.turn) * aside, std::sin(eye.turn) * level + std::cos(eye.turn) * aside, std::sin(eye.up) + std::cos(eye.up) * above};
}

// An eye right over the middle, the voxel that a pixel of its picture is in at a height, and
// where the top of that shows in the picture from afar.
const Eye kOver{kMiddle, kMiddle, 300, 0, -kQuarter, 2 * std::atan(0.25)};
Point over(int right, int down, int z) {
    const Place at = along({kOver.x, kOver.y, kOver.z}, toward(kOver, right, down), kOver.z - z);
    return {static_cast<int>(std::floor(at[0])), static_cast<int>(std::floor(at[1]))};
}
Point fromAfar(Point voxel, int top) { return {2 * (voxel.x - voxel.y), voxel.x + voxel.y - 9 * kCellVoxels - 2 * top}; }

// The same number for each of some lines.
Volume::Ways filled(double number) {
    Volume::Ways all;
    all.fill(static_cast<float>(number));
    return all;
}

// Visits the pixels of a picture.
template <typename Visit>
void eachPixel(Visit visit) {
    for (int i = 0; i < Sight::kWide * Sight::kHigh; i++) visit(i % Sight::kWide - Sight::kWide / 2, i / Sight::kWide - Sight::kHigh / 2);
}

}  // namespace

// What is told to be in a part of a picture is what is before the eye in the middle of it: each
// thing by how near it is, until one that lies there and rests, and first of all what is only felt;
// and the ground under it, however high that is. Where a place is told to show, it does.
TEST(Aimed) {
    Dice dice;
    Scene scene;
    constexpr int kMoves = 3, kGlassy = 4, kLying = 50;
    scene.models = {Pool::made({{12, 8, 0, 8}}), Pool::made({{14, 4, 0, 24}}), Pool::made({{8, 16, 0, 2}}), moving(), shell(true)};
    scene.lying = kLying;
    std::vector<std::set<Where>> voxels;
    for (int i = 0; i < 2 * kLying; i++) {
        scene.things.push_back({dice.next(5), 3 + dice.next(3), 3 + dice.next(3), dice.next(40) - 12, dice.next(8), 0, i % 9 == 8 && i >= kLying ? Look::kFelt : Look::kLit, -1, dice.next(31) - 15, dice.next(31) - 15});
        Scene one = scene;
        one.things = {scene.things.back()};
        voxels.push_back(::voxels(one, 1));
    }
    // (A cell of the grid is so many pixels wide.)
    constexpr int kSide = 5;
    constexpr Area kPart{3, 2, Sight::kWide / kSide, Sight::kHigh / kSide};
    std::tie(scene.left, scene.top, scene.width, scene.height) = std::tuple{kPart.x, kPart.y, kPart.width, kPart.height};
    auto through = [&](Point cell) { return toward(*scene.eye, (cell.x - kPart.x) * kSide + kSide / 2 - Sight::kWide / 2, (cell.y - kPart.y) * kSide + kSide / 2 - Sight::kHigh / 2); };
    std::array<int, 7> many{};
    for (int i = 0; i < 1000; i++) {
        const bool hilly = i % 2 == 1;
        scene.heights = {hilly ? 9 : 0, hilly ? 9 : 0};
        for (int &high : scene.heights.all()) high = dice.next(20) * kBlockVoxels;
        // (It looks at one of them, or not far past it.)
        const Place from{dice.near(300) - 30, dice.near(300) - 30, dice.near(80) + (hilly ? 80 : -20)};
        const std::set<Where> &one = voxels[static_cast<std::size_t>(dice.next(2 * kLying))];
        const Where &to = *std::next(one.begin(), dice.next(static_cast<int>(one.size())));
        scene.eye = Eye{from[0], from[1], from[2], std::atan2(to[1] - from[1], to[0] - from[0]), std::atan2(to[2] - from[2], std::hypot(to[0] - from[0], to[1] - from[1])), 0.1 + dice.near(1) * dice.near(1)};
        const Point cell{kPart.x + dice.next(kPart.width + 2) - 1, kPart.y + dice.next(kPart.height + 2) - 1};
        const bool in = kPart.has(cell);
        const Place way = through(cell);
        std::vector<std::pair<double, int>> met;
        for (int j = 0; in && j < static_cast<int>(voxels.size()); j++) {
            const Placed &thing = scene.things[static_cast<std::size_t>(j)];
            if (thing.model == kGlassy || (thing.model == kMoves && j < kLying)) continue;
            const double far = until(voxels[static_cast<std::size_t>(j)], from, way, 0);
            if (far < kNever) met.emplace_back(thing.look == Look::kFelt ? far - 1e6 : far, j);
        }
        std::sort(met.begin(), met.end());
        std::vector<int> told;
        for (const auto &[far, j] : met) {
            told.push_back(j);
            if (j < kLying) break;
        }
        CHECK(scene.seen(cell.x, cell.y) == told);
        many[std::min<std::size_t>(told.size(), 3)]++;

        // (From under the ground it is there where it comes out.)
        const Point over = scene.eye->cell();
        auto [far, ground] = deep(scene, Area{over.x - 40, over.y - 40, 81, 81}, from, way, 0);
        if (from[2] < 0) far = way[2] > 0 ? -from[2] / way[2] : kNever;
        const bool on = in && far < kFarthest * kCellVoxels;
        if (on && from[2] < 0) {
            const Place at = along(from, way, far);
            ground = {static_cast<int>(std::floor(at[0] / kCellVoxels)), static_cast<int>(std::floor(at[1] / kCellVoxels))};
        }
        CHECK(scene.under(cell.x, cell.y) == (on ? std::optional(ground) : std::nullopt));
        many[4] += on ? 1 : 0;
        many[6] += on && hilly ? 1 : 0;

        // (As far ahead as a place is, the lines through the cells of the grid are as far apart.)
        const Point level{dice.next(10), dice.next(10)};
        const int z = dice.next(40) - 10;
        const Place place{(level.x + 0.5) * kCellVoxels, (level.y + 0.5) * kCellVoxels, static_cast<double>(scene.high(level) + z)};
        auto less = [](const Place &one, const Place &other) { return Place{one[0] - other[0], one[1] - other[1], one[2] - other[2]}; };
        auto times = [](const Place &one, const Place &other) { return one[0] * other[0] + one[1] * other[1] + one[2] * other[2]; };
        const double ahead = times(less(place, from), toward({0, 0, 0, scene.eye->turn, scene.eye->up, 1e-9}, 0, 0));
        const Place first = along(from, through({kPart.x, kPart.y}), ahead);
        const Place right = less(along(from, through({kPart.x + 1, kPart.y}), ahead), first);
        const Place down = less(along(from, through({kPart.x, kPart.y + 1}), ahead), first);
        auto cells = [&](const Place &way) { return static_cast<int>(std::lround(times(less(place, first), way) / times(way, way))); };
        const Point shows{kPart.x + cells(right), kPart.y + cells(down)};
        CHECK(scene.shown(level.x, level.y, z) == (ahead > 0 && kPart.has(shows) ? std::optional(shows) : std::nullopt));
        many[5] += ahead > 0 && kPart.has(shows) ? 1 : 0;
    }
    for (const int times : many) CHECK(times > 15);
}

// A line ends at the first voxel in its way, at the side by which it gets in, from wherever
// it comes and however far on it begins, or in the earth under a cell; as long as nothing is near
// it goes on at once.
TEST(Lines) {
    Dice dice;
    Crew crew;
    Volume volume;
    int met = 0, buried = 0, dark = 0;
    double cleared = 0;
    for (int round = 0; round < 12; round++) {
        Scene scene = strewn(dice);
        scene.set = static_cast<std::uint64_t>(round + 1);
        for (int i = 0; i < 40; i++) scene.things.push_back({dice.next(12), 1 + dice.next(9), 1 + dice.next(9), dice.next(30) - kEarth, dice.next(8)});
        const bool hilly = round % 2 == 1;
        if (hilly) raise(scene, dice, 50);
        // (Once in a while a part of it is beyond the window.)
        const Point middle = round % 3 == 2 ? Point{dice.next(8) - 31, dice.next(8) + 32} : Point{dice.next(9), dice.next(9)};
        volume.fill(scene, middle, 0, crew);
        const Point corner = volume.corner();
        const Area window{corner.x, corner.y, Volume::kWide, Volume::kWide};
        auto cellOf = [](const Where &voxel) { return Point{rounds(voxel[0], kCellVoxels), rounds(voxel[1], kCellVoxels)}; };
        auto up = [&](const Where &voxel) { return voxel[2] - scene.high(cellOf(voxel)) + kEarth; };
        std::set<Where> all = voxels(scene, scene.things.size());
        std::erase_if(all, [&](const Where &voxel) { return !window.has(cellOf(voxel)) || up(voxel) < 0 || up(voxel) >= Volume::kStories * kCellVoxels; });
        // Under that the earth of a cell goes on as the lowest cube of it is, down to where that of the
        // lowest cell begins; and where nothing is in that cube it is dark, as under all.
        int lowest = 0;
        for (Point at : window) lowest = std::min(lowest, scene.high(at) - kEarth);
        std::map<std::pair<int, int>, int> darkFrom;
        for (const Where &voxel : all) {
            const Point cell = cellOf(voxel);
            const int from = up(voxel) < kCellVoxels ? lowest : scene.high(cell) - kEarth;
            const auto [found, fresh] = darkFrom.try_emplace({cell.x, cell.y}, from);
            found->second = std::min(found->second, from);
        }
        std::vector<Where> under;
        for (const Where &voxel : all) {
            for (int z = voxel[2] - kCellVoxels; up(voxel) < kCellVoxels && z >= lowest; z -= kCellVoxels) under.push_back({voxel[0], voxel[1], z});
        }
        all.insert(under.begin(), under.end());
        auto isDark = [&](const Where &voxel) {
            const auto found = darkFrom.find({cellOf(voxel).x, cellOf(voxel).y});
            return found != darkFrom.end() && voxel[2] < found->second;
        };
        // (Where nothing lies there is no earth, and a line is lost so deep under that.)
        std::vector<Point> bare;
        for (Point at : window) {
            if (!darkFrom.contains({at.x, at.y})) bare.push_back(at);
        }
        auto untilDark = [&](const Place &from, const Place &way) {
            double far = kNever;
            for (const auto &[cell, top] : darkFrom) {
                const double x = cell.first * kCellVoxels, y = cell.second * kCellVoxels;
                const auto [begins, ends] = Box{{x, y, -1e6}, {x + kCellVoxels, y + kCellVoxels, static_cast<double>(top)}}.crossed(from, way);
                if (ends - begins > 0.02) far = std::min(far, begins);
            }
            return far;
        };
        for (int i = 0; i < 24; i++) {
            std::array<Place, Volume::kLines> from, way;
            std::array<Volume::Ways, 3> start, ways;
            Volume::Ways least;
            for (std::size_t line = 0; line < way.size(); line++) {
                Where in{};
                do {
                    from[line] = {dice.near(500) - 100, dice.near(500) - 100, dice.near(200) - (hilly ? 20 : kEarth)};
                    for (std::size_t j = 0; j < 3; j++) in[j] = static_cast<int>(std::floor(from[line][j]));
                } while (all.contains(in) || isDark(in));
                way[line] = someWay(dice, from[line], all);
                // (Every other one from farther back, but it looks only from there on.)
                const double back = line % 2 == 0 ? 0 : dice.near(90);
                const Place behind = along(from[line], way[line], -back);
                least[line] = static_cast<float>(back);
                for (std::size_t j = 0; j < 3; j++) {
                    start[j][line] = static_cast<float>(behind[j] - std::array{corner.x * kCellVoxels, corner.y * kCellVoxels, 0}[j]);
                    ways[j][line] = static_cast<float>(way[line][j]);
                }
            }
            std::array<std::optional<Volume::Hit>, Volume::kLines> hits;
            volume.along(start, ways, least, [&](std::size_t line, const Volume::Hit &hit) {
                hits[line] = hit;
                return true;
            });
            for (std::size_t line = 0; line < way.size(); line++) {
                const double nearest = std::min(until(all, from[line], way[line]), untilDark(from[line], way[line]));
                if (!hits[line]) {
                    CHECK(nearest == kNever || deep(scene, bare, from[line], way[line], kEarth).first < nearest + 0.01);
                    continue;
                }
                met++;
                const Volume::Hit &hit = *hits[line];
                const double far = hit.far - least[line];
                const Where voxel{hit.x + corner.x * kCellVoxels, hit.y + corner.y * kCellVoxels, hit.z};
                buried += hit.over < -kEarth ? 1 : 0;
                dark += isDark(voxel) ? 1 : 0;
                CHECK((all.contains(voxel) || isDark(voxel)) && far < nearest + 0.01 && volume.solid(hit.x, hit.y, hit.z));
                const Paint &paint = hit.cube->paint(hit.block, hit.bit);
                CHECK((Color{paint.r, paint.g, paint.b} == Color{kNothing.r, kNothing.g, kNothing.b}) == isDark(voxel) && hit.over == hit.z - scene.high(cellOf(voxel)));
                // It is on the side that it is said to be, and goes into it.
                const Place at = along(from[line], way[line], far);
                const std::size_t by = hit.face % 3 == 0 ? 2 : hit.face % 3 == 1 ? 1
                                                                                 : 0;
                const bool looksUp = hit.face < 3;
                CHECK(std::abs(at[by] - voxel[by] - (looksUp ? 1 : 0)) < 0.01 && (way[line][by] < 0) == looksUp);
                for (std::size_t j = 0; j < 3; j++) CHECK(at[j] > voxel[j] - 0.01 && at[j] < voxel[j] + 1.01);
            }
            const float far = volume.clear({start[0][0], start[1][0], start[2][0]}, {ways[0][0], ways[1][0], ways[2][0]}, 300);
            cleared += far;
            for (double part = 0; part < far; part += 7) {
                const Place at = along(from[0], way[0], part);
                CHECK(std::none_of(all.begin(), all.end(), [&](const Where &voxel) {
                    return std::abs(at[0] - voxel[0] - 0.5) < 4.49 && std::abs(at[1] - voxel[1] - 0.5) < 4.49 && std::abs(at[2] - voxel[2] - 0.5) < 4.49;
                }));
                CHECK(std::ranges::none_of(darkFrom, [&](const auto &earth) {
                    const double x = earth.first.first * kCellVoxels, y = earth.first.second * kCellVoxels;
                    return at[0] > x - 3.99 && at[0] < x + kCellVoxels + 3.99 && at[1] > y - 3.99 && at[1] < y + kCellVoxels + 3.99 && at[2] < earth.second + 3.99;
                }));
            }
        }
    }
    CHECK(met > 800 && met < 2200 && buried > 100 && dark > 50 && buried > dark + 30 && cleared > 20000);

    // What is closed in on all sides is as solid as those, and glass is not.
    Scene scene;
    for (const bool glass : {false, true}) {
        scene.models = {shell(glass)};
        scene.things = {{0, 0, 0}};
        scene.set += 100;
        volume.fill(scene, {0, 0}, 0, crew);
        const int middle = Volume::kWide / 2 * kCellVoxels;
        CHECK(volume.solid(middle, middle, 0) != glass && volume.solid(middle + 5, middle + 5, 5) != glass);
        CHECK(!volume.solid(middle + 10, middle, 0) && !volume.solid(middle, middle, -1) && !volume.solid(-1, 0, 0) && !volume.solid(0, 0, 1 << 20));
        // (Under all that is there is earth.)
        CHECK(!volume.solid(middle, middle, -kEarth) && volume.solid(middle, middle, -kEarth - 1) && !volume.solid(middle - 1, middle, -kEarth - 1));
        CHECK(volume.cube({Volume::kWide / 2, Volume::kWide / 2}, kEarth / kCellVoxels)->clear == glass);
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
            const Volume::Cube *cube = volume.cube({Volume::kWide / 2, Volume::kWide / 2}, story);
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
            CHECK(volume.solid(middle + lies.x, middle + lies.y, lies.z) == (x < kWide));
        }
    }
    scene.things = {{1, 0, 0}};
    for (const long tick : {0L, 1L, 3L, 4L}) CHECK(count(tick).first == (tick % 4 == 0 ? 64 : 512));
    // What is the same on two cells is there once, however high these are.
    scene.things = {{1, 0, 0}, {1, 1, 0, 8}, {1, 2, 0, 9}};
    scene.heights = {2, 1, 0};
    scene.heights.at(1, 0) = 8;
    count(0);
    auto pile = [&](int x) { return &volume.pile({Volume::kWide / 2 + x, Volume::kWide / 2}); };
    CHECK(pile(0) == pile(1) && pile(0) != pile(2) && volume.ground({Volume::kWide / 2 + 1, Volume::kWide / 2}) == 8);
    const int beside = (Volume::kWide / 2 + 1) * kCellVoxels;
    CHECK(volume.solid(beside, beside - kCellVoxels, 8) && !volume.solid(beside, beside - kCellVoxels, 7) && !volume.solid(beside, beside - kCellVoxels, 12));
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
        eachPixel([&](int right, int down) {
            if (seen.at(right, down) != nothing) box = {std::min(box[0], right), std::min(box[1], down), std::max(box[2], right + 1), std::max(box[3], down + 1)};
        });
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
        CHECK(sight(tracer, scene).at(0, 0) == lit(own, kSolid, front(quarter), {{256, 256, 256}, 256, 0, 255}));
        for (const bool above : {false, true}) {
            scene.eye = Eye{kMiddle, kMiddle, above ? 60.0 : -30.0, turn, above ? -kQuarter : kQuarter, 1};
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
// So are marks and stains.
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
    pool.scene.marks = {{4, 5, {0, 255, 0}}, {3, 4, {120, 40, 200}}, {4, 6, {0, 255, 0}}};
    pool.shows({Pool::kFloor}, things);
    for (Placed &thing : pool.scene.things) {
        if (thing.look == Look::kLit && (thing.model == Pool::kTable || (thing.x == 4 && thing.y == 3))) std::tie(thing.stain, thing.stainTurn) = std::pair{static_cast<int>(Pool::kStain), 1};
    }
    pool.scene.changes++;
    const Pool::Pixels afar = pool.at(0);
    pool.scene.eye = kOver;
    const Sight seen = anew(pool.scene);
    std::set<int> tones;
    std::array<int, 7> many{};
    eachPixel([&](int right, int down) {
        auto at = [&](int z) { return over(right, down, z); };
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
        if (which == 0 ? hidden : all.at(which - 1).look == Look::kFelt) return;
        const int high = which == 0 ? 0 : all.at(which - 1).high;
        const Point shows = fromAfar(at(high), high);
        if (std::abs(shows.x) >= Pool::kWide / 2 || std::abs(shows.y) >= Pool::kMiddle) return;
        // (There whoever stands on a cell is lit as the middle of that is.)
        CHECK(std::abs(Pool::red(afar, shows) - seen.at(right, down)[0]) < (which == 0 ? 1 : 3));
        tones.insert(seen.at(right, down)[0]);
        many.at(which)++;
    });
    CHECK(many[0] > 4000 && many[1] > 3 && many[2] > 50 && many[3] > 400 && many[4] > 100 && tones.size() > 20);

    // A side that looks to a lamp is brighter than the one that looks away, and right under
    // one each is as bright as if there were none.
    pool.scene.light = {0, 0};
    pool.scene.marks.clear();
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
        const Point way = ahead(quarter);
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

// Where a cell is higher than those about it, they have as much light as if that much of the same
// stood on theirs; and its own ground has as much as if all about were as high.
TEST(Hilly) {
    Dice dice;
    enum : std::uint8_t { kFloor,
                          kRock };
    constexpr int kHigh = 24;
    Scene scene;
    scene.models = {Pool::made({{0, 32, 0, 12}}), Pool::made({{0, 32, 0, kHigh}})};
    scene.opaque = Field{11, 11};
    scene.light = {11, 11};
    for (auto &light : scene.light.all()) light = {0.5F + static_cast<float>(dice.next(50)) / 100, 0.7F, 0.6F};
    Cells<int> heights{11, 11, 0};
    for (Point at : Area{1, 1, 9, 9}) heights.at(at) = dice.next(4) == 0 ? kHigh : 0;
    heights.at(4, 4) = kHigh;
    for (const Point at : {Point{3, 4}, Point{5, 7}}) {
        heights.at(at) = 0;
        scene.lamps.push_back(hung(scene.opaque, {at, 7, {255, 220, 180}}));
    }
    scene.eye = kOver;
    // That land, as it is or with the rock of what is high standing on the ground; or all of it as high.
    auto seen = [&](bool said, int all = 0) {
        scene.things.clear();
        scene.heights = said ? heights : Cells<int>{0, 0};
        for (const Point at : Area{0, 0, 11, 11}) {
            const int high = std::max(all, heights.at(at)), ground = said ? high : 0;
            scene.things.push_back({kFloor, at.x, at.y, ground - kUnder});
            if (high > 0) scene.things.push_back({kRock, at.x, at.y, said ? -kUnder : 0});
            if (said) {
                scene.heights.at(at) = high;
                for (Placed &thing : scene.things | std::views::reverse | std::views::take(high > 0 ? 2 : 1)) thing.ground = ground;
            }
        }
        scene.changes++;
        return anew(scene);
    };
    const Sight even = seen(true, kHigh), stands = seen(false), land = seen(true);
    Volume volume;
    Crew crew;
    volume.fill(scene, kOver.cell(), 0, crew);
    const Point corner = volume.corner();
    std::array<int, 3> many{};
    eachPixel([&](int right, int down) {
        const Place way = toward(kOver, right, down), from{kOver.x - corner.x * kCellVoxels, kOver.y - corner.y * kCellVoxels, kOver.z};
        std::array<Volume::Ways, 3> eyes, ways;
        for (std::size_t i = 0; i < 3; i++) std::tie(eyes[i], ways[i]) = std::pair{filled(from[i]), filled(way[i])};
        volume.along(eyes, ways, filled(0), [&](std::size_t, const Volume::Hit &hit) {
            if (hit.face != kTop) return true;
            const bool low = hit.z < 0;
            CHECK(land.at(right, down) == (low ? stands : even).at(right, down));
            many[low ? 0 : 1]++;
            many[2] += low && land.at(right, down)[0] < even.at(right, down)[0] ? 1 : 0;
            return true;
        });
    });
    CHECK(many[0] > 5000 && many[1] > 2000 && many[2] > 1000);

    // The side of a hill is lit as that of what stands on the ground before it.
    heights.fill(0);
    heights.at(4, 4) = kHigh;
    seen(true);
    for (int quarter = 0; quarter < 4; quarter++) {
        const Point way = ahead(quarter);
        scene.lamps = {hung(scene.opaque, {Point{4, 4} - way - way, 7, {255, 255, 255}})};
        auto side = [&](int turn) {
            scene.eye = about(turn * kQuarter, 60, kHigh / 2);
            scene.changes++;
            return anew(scene).at(0, 0)[0];
        };
        CHECK(side(quarter) * 7 > side(quarter + 2) * 10);
    }
}

// What lies on a cell is told from the ground of that, and what is put there besides is not.
TEST(Grounds) {
    Scene scene;
    Model firm = Pool::made({{0, 32, 0, 7}});
    firm.firm = true;
    scene.models = {firm};
    scene.piles = {9, 9};
    scene.piles.at(4, 4) = {{0, 4, 4, 2}};
    scene.put = {{0, 5, 4, 7}};
    scene.heights = {9, 9, 0};
    scene.heights.at(4, 4) = 40;
    scene.heights.at(5, 4) = -20;
    scene.eye = about(0, 80, 40);
    scene.gather();
    CHECK(scene.things.size() == 2 && scene.things[0].z == 42 && scene.things[0].ground == 40 && scene.things[1].z == 7 && scene.things[1].ground == -20);
    CHECK(scene.ground({4, 4}, {0, 0}) == 49 && scene.ground({5, 4}, {0, 0}) == -20 && scene.ground({6, 4}, {0, 0}) == 0);
}

// In the light of the sun is all that nothing solid stands before, whole voxels of it, and the rest
// has that of the sky alone; what is far off fades into that; and where nothing is, it shows.
TEST(Sunny) {
    Dice dice;
    Crew crew;
    std::array<int, 4> many{};
    for (int round = 0; round < 8; round++) {
        Scene scene = strewn(dice);
        scene.models.push_back(Pool::made({{0, 32, 0, 12}}));
        for (const char *kind : {"_diffuse", "_glass", "_emit"}) scene.models.push_back(Pool::made({{8, 16, 0, 9}}, true, "\xc8\x64\x32\xff", kind));
        for (const Point at : Area{1, 1, 9, 9}) scene.things.push_back({12, at.x, at.y, -kUnder});
        // (Glass, a fire and what is only felt take no light from anything.)
        for (int i = 0; i < 9; i++) scene.things.push_back({13 + i % 3, 2 + i % 3 * 3, 2 + i / 3 * 3, 40, 0, 0, i % 3 == 0 ? Look::kFelt : Look::kLit});
        if (round % 2 == 1) raise(scene, dice, 10);
        scene.light = {11, 11, {0, 0, 0}};
        scene.time = 0.29 + 0.06 * round;
        scene.eye = about(dice.near(6), 170, 90);
        scene.eye->up = -0.35;
        const Air air(*scene.time);
        const Sight seen = anew(scene);
        const std::set<Where> all = voxels(scene, 81);
        // The floors, and the earth under each cell that anything reaches on to.
        std::vector<Box> solids;
        std::set<std::pair<int, int>> lies;
        for (const Where &voxel : all) lies.emplace(voxel[0] >> 5, voxel[1] >> 5);
        for (const Placed &floor : scene.things | std::views::drop(81) | std::views::take(81)) {
            const double x = floor.x * kCellVoxels, y = floor.y * kCellVoxels;
            solids.push_back({{x, y, static_cast<double>(floor.z)}, {x + kCellVoxels, y + kCellVoxels, static_cast<double>(floor.z + kUnder)}});
            lies.emplace(floor.x, floor.y);
        }
        for (const auto &[column, row] : lies) {
            const double x = column * kCellVoxels, y = row * kCellVoxels;
            solids.push_back({{x, y, -1e6}, {x + kCellVoxels, y + kCellVoxels, static_cast<double>(scene.high({column, row}) - kEarth)}});
        }
        Volume volume;
        volume.fill(scene, scene.eye->cell(), 0, crew);
        const Point corner = volume.corner();
        const Place from{scene.eye->x - corner.x * kCellVoxels, scene.eye->y - corner.y * kCellVoxels, scene.eye->z};
        eachPixel([&](int right, int down) {
            if ((right * 3 + down) % 7 != 0) return;
            const Place way = toward(*scene.eye, right, down);
            const auto shows = [&](std::uint32_t color) { return seen.at(right, down) == std::array{static_cast<int>(color >> 16 & 255), static_cast<int>(color >> 8 & 255), static_cast<int>(color & 255)}; };
            std::array<Volume::Ways, 3> eyes, ways;
            for (std::size_t i = 0; i < 3; i++) std::tie(eyes[i], ways[i]) = std::pair{filled(from[i]), filled(way[i])};
            std::optional<Volume::Hit> hit;
            volume.along(eyes, ways, filled(0), [&](std::size_t, const Volume::Hit &first) {
                hit = first;
                return true;
            });
            if (!hit) {
                CHECK(shows(air.sky({static_cast<float>(way[0]), static_cast<float>(way[1]), static_cast<float>(way[2])})));
                many[0]++;
                return;
            }
            const auto [x, y, z] = std::array{hit->x, hit->y, hit->z};
            const Paint &paint = hit->cube->paint(hit->block, hit->bit);
            if ((paint.matter & (kGlass | kGlow)) != 0 || lookOf(paint) != Look::kLit) {
                many[3]++;
                return;
            }
            const bool above = !volume.solid(x, y, z + 1);
            const bool edge = above && hit->face != kBottom && !(volume.solid(x + 1, y, z) && volume.solid(x - 1, y, z) && volume.solid(x, y + 1, z) && volume.solid(x, y - 1, z));
            const auto &sun = air.toward();
            const int *side = kToward[above ? kTop : hit->face], *looks = kToward[hit->face];
            const Place at{corner.x * kCellVoxels + x + 0.5 + 0.75 * side[0], corner.y * kCellVoxels + y + 0.5 + 0.75 * side[1], z + 0.5 + 0.75 * side[2]};
            const Place there{sun[0], sun[1], sun[2]};
            const auto stopped = [&](double well) {
                return until(all, at, there, well) < kNever || std::ranges::any_of(solids, [&](const Box &one) {
                           const auto [begins, ends] = one.crossed(at, there);
                           return ends > std::max(begins, 0.0) + well;
                       });
            };
            const bool dark = stopped(1e-3);
            if (stopped(-5e-3) != dark) return;  // (It but grazes something.)
            // (How open it is there to the sky is for the other tests, and where an edge is raised.)
            auto is = [&](bool lit) {
                for (int i = 0; i < 2 * (Air::kOpen + 1); i++) {
                    const auto &light = air.light(static_cast<std::size_t>(edge ? int{kRimmed} : hit->face), lit, i / 2);
                    auto part = [&](int own, std::size_t c) { return static_cast<std::uint32_t>(std::min(255, own * light[c] * (2 + i % 2) / 2 >> 8)); };
                    const std::uint32_t own = part(paint.r, 0) << 16 | part(paint.g, 1) << 8 | part(paint.b, 2);
                    if (shows(air.far(own, {static_cast<float>(x + 0.5 - from[0]), static_cast<float>(y + 0.5 - from[1]), static_cast<float>(z + 0.5 - from[2])}))) return true;
                }
                return false;
            };
            const bool faces = edge || sun[0] * static_cast<float>(looks[0]) + sun[1] * static_cast<float>(looks[1]) + sun[2] * static_cast<float>(looks[2]) > 0;
            CHECK(is(faces && !dark));
            if (faces && !is(dark)) many[dark ? 1 : 2]++;
        });
    }
    CHECK(many[0] > 1000 && many[1] > 500 && many[2] > 1000 && many[3] > 500);
}

// Under what lies on a cell the earth goes on as its lowest 32 voxels: a high cliff looks the same
// all the way down. Where nothing is in those it is dark, under a sky too, and where nothing lies at
// all there is none.
TEST(Cliffs) {
    Scene scene;
    enum : std::uint8_t { kRed,
                          kGreen,
                          kFloor };
    scene.models = {Pool::made({{0, 32, 0, 16}}), Pool::made({{0, 32, 0, 16}}, false, "\x32\xc8\x64\xff"), Pool::made({{0, 32, 0, 12}})};
    constexpr int kLevel = 20, kHigh = 400, kBrink = 9;
    std::vector<int> grounds;
    scene.heights = {kLevel, kLevel, 0};
    for (const Point at : Area{kBrink, 0, kLevel - kBrink, kLevel}) scene.heights.at(at) = kHigh;
    auto with = [&](const std::vector<int> &layers, int from, int z) {
        scene.things.clear();
        for (const Point at : scene.heights.area()) {
            const int high = scene.high(at);
            scene.things.push_back({kFloor, at.x, at.y, high - kUnder});
            for (int up = high + from; const int layer : layers) scene.things.push_back({layer, at.x, at.y, std::exchange(up, up + 16)});
        }
        for (Placed &thing : scene.things) thing.ground = scene.high({thing.x, thing.y});
        scene.eye = Eye{5 * kCellVoxels, 10 * kCellVoxels, static_cast<double>(z), 0, 0, 2 * std::atan(0.5)};
        scene.changes++;
        return anew(scene);
    };
    for (const std::optional<double> time : {std::optional<double>{}, {0.35}, {0.65}}) {
        scene.time = time;
        const std::vector<int> bands{kRed, kGreen, kRed, kGreen};
        const Sight seen = with(bands, -kEarth, 300);
        CHECK(std::set(seen.pixels.begin(), seen.pixels.end()).size() > 1);
        for (const int z : {268, 236, 204, 172, 140}) CHECK(with(bands, -kEarth, z).pixels == seen.pixels);
        CHECK(with(bands, -kEarth, 220).pixels != seen.pixels);
        const Sight hollow = with({}, 0, 200);
        eachPixel([&](int right, int down) { CHECK(std::ranges::max(hollow.at(right, down)) < 40); });
        // (The sun does not come through that either, from behind the cliff.)
        scene.eye->up = -kQuarter;
        grounds.push_back(std::ranges::max(anew(scene).at(0, 0)));
        scene.eye->up = 0;
        std::erase_if(scene.things, [&](const Placed &thing) { return thing.x >= kBrink; });
        scene.changes++;
        const int beyond = std::ranges::max(anew(scene).at(0, 0));
        CHECK(time ? beyond > 100 : beyond == 10);
    }
    CHECK(grounds[1] + 20 < grounds[2]);

    // A lamp on the ground before it throws the shade of a post on its foot.
    scene.time = std::nullopt;
    scene.opaque = Field{kLevel, kLevel};
    scene.lamps = {hung(scene.opaque, {{5, 10}, 8, {255, 255, 255}})};
    scene.models.push_back(Pool::made({{12, 8, 0, 36}}));
    scene.models.back().casts = true;
    with({kRed, kGreen, kRed, kGreen}, -kEarth, 8);
    std::tie(scene.eye->y, scene.eye->turn) = std::pair{12.5 * kCellVoxels, std::atan2(-2, 4)};
    const Sight bright = anew(scene);
    scene.things.push_back({3, 7, 10});
    scene.changes++;
    CHECK(std::ranges::max(anew(scene).at(0, 0)) < std::ranges::max(bright.at(0, 0)) - 20);
}

// What is as far off as the level is laid shows as the sky does there, be it solid, glass or water,
// or seen in that; and where nothing is, water shows the sky, and the moon on it.
TEST(Distant) {
    Scene scene;
    enum : std::uint8_t { kWall,
                          kGlassy,
                          kBed,
                          kWater };
    scene.models = {Pool::made({{0, 32, 0, 60}}), Pool::made({{0, 32, 0, 60}}, true), Pool::made({{0, 32, 2, 3}}), Pool::made({{0, 32, 10, 11}}, true)};
    scene.water = {40, 40, {0.5F, 0.6F, 0.9F}};
    constexpr int kEnd = 35;
    auto sky = [&](const Air &air, int right, int down) {
        const Place way = toward(*scene.eye, right, down);
        const std::uint32_t tone = air.far(0, {static_cast<float>(way[0] * 1e6), static_cast<float>(way[1] * 1e6), static_cast<float>(way[2] * 1e6)});
        return std::array{static_cast<int>(tone >> 16 & 255), static_cast<int>(tone >> 8 & 255), static_cast<int>(tone & 255)};
    };
    auto apart = [](const std::array<int, 3> &one, const std::array<int, 3> &other) { return std::max({std::abs(one[0] - other[0]), std::abs(one[1] - other[1]), std::abs(one[2] - other[2])}); };
    for (const double time : {0.5, 0.0}) {
        scene.time = time;
        const Air air(time);
        // From the near edge of its cell, and high enough to see some of the water there.
        scene.eye = Eye{4 * kCellVoxels + 0.5, kMiddle, 600, 0, -0.544, 0.1};
        for (const std::vector<int> &layers : {std::vector<int>{}, {kWall}, {kGlassy}, {kBed, kWater}}) {
            scene.things.clear();
            for (const int layer : layers) {
                for (int y = 0; y < 10; y++) scene.things.push_back({layer, kEnd, y, -12});
            }
            scene.changes++;
            const Sight seen = anew(scene);
            eachPixel([&](int right, int down) { CHECK(apart(seen.at(right, down), sky(air, right, down)) <= 3); });
        }
        // A long water before the eye, with such a wall behind it and without.
        scene.eye = Eye{4 * kCellVoxels + 0.5, kMiddle, 12, 0, -0.06, 0.1};
        auto with = [&](int wall) {
            scene.things.clear();
            for (const Point at : Area{4, 0, 28, 10}) {
                for (const int layer : {kBed, kWater}) scene.things.push_back({layer, at.x, at.y, -12});
            }
            for (int i = 0; i < 20; i++) scene.things.push_back({wall, kEnd, i % 10, i / 10 * 60});
            scene.changes++;
            return anew(scene);
        };
        const Sight behind = with(kWall), before = with(kGlassy);
        // (The sky has whole squares there, and what is before it none.)
        eachPixel([&](int right, int down) { CHECK(apart(behind.at(right, down), before.at(right, down)) <= 20); });
        const auto shows = before.at(0, 0);
        CHECK(std::abs(shows[0] - sky(air, 0, 0)[0]) < 45 && shows[2] > shows[0]);
    }
}

// What stands on the ground has lit upper edges, all voxels right over which something else shows
// that is farther behind, and not a part of it or nothing at all. By day they are so in that light.
TEST(Raised) {
    Scene scene;
    enum : std::uint8_t { kPost,
                          kWall,
                          kHigher,
                          kGlassy,
                          kLow };
    const std::array<std::uint32_t, 4> wall{0, 32, 0, 60};
    scene.models = {Pool::made({{14, 4, 0, 24}}), Pool::made({wall}), Pool::made({{14, 4, 0, 32}}), Pool::made({wall}, true), Pool::made({{14, 4, 0, 4}})};
    const Tone own{200, 100, 50};
    for (int i = 0; i < 8; i++) {
        const int quarter = i % 4;
        const Point way = ahead(quarter);
        scene.time = i < 4 ? std::nullopt : std::optional(0.5);
        // The light of day on a side, besides that of the lamps.
        const Air air(scene.time.value_or(0));
        auto shows = [&](const Tone &lamps, int face, bool edge) {
            Tone tone = lamps;
            if (!scene.time) return tone;
            const auto &day = air.light(static_cast<std::size_t>(face), true, Air::kOpen);
            for (std::size_t c = 0; c < 3; c++) tone[c] = std::min(255, (tone[c] * air.lamps() + own[c] * day[c] * (edge ? 3 : 2) / 2) >> 8);
            return tone;
        };
        // So many cells behind, and so many voxels.
        auto behind = [&](int model, int cells, int voxels = 0, int z = 0) { return Placed{model, 4 + way.x * cells, 4 + way.y * cells, z, 0, 0, Look::kLit, -1, way.x * voxels, way.y * voxels}; };
        // Whether the upper edge of a post is lit, with others behind it. (From 50 voxels before it
        // each of them is two pixels high.)
        scene.eye = about(quarter * kQuarter, 52, 24.5);
        auto raised = [&](std::vector<Placed> things, int z = 0) {
            things.push_back({kPost, 4, 4, z});
            scene.things = things;
            scene.changes++;
            scene.eye->z = z + 24.5;
            const Sight seen = anew(scene);
            // (The upper edge is its voxel 23.)
            auto tone = [&](int voxel, bool edge) { return shows(lit(own, kSolid, front(quarter), {{256, 256, 256}, 256, (z + voxel) / kBlockVoxels, 255}, edge), voxel == 23 ? kRimmed : front(quarter), edge); };
            const bool is = seen.at(0, 1) == tone(23, true);
            CHECK(seen.at(0, 1) == tone(23, is) && seen.at(0, 2) == tone(23, is) && seen.at(0, 3) == tone(22, false) && seen.at(0, 4) == tone(22, false));
            return is;
        };
        CHECK(raised({behind(kWall, 3)}) && raised({behind(kWall, 3, 0, -kUnder)}) && raised({behind(kWall, 3), behind(kGlassy, 2)}));
        CHECK(!raised({}) && !raised({behind(kGlassy, 2)}));
        CHECK(raised({behind(kWall, 3), behind(kHigher, 0, 24)}) && !raised({behind(kWall, 3), behind(kHigher, 0, 12)}));
        CHECK(!raised({behind(kWall, 3)}, -kUnder) && raised({behind(kWall, 3)}, 1 - kUnder));
        // From above it is the edge that is farthest off, however near the ground behind is.
        for (const auto &[model, high] : {std::pair{kPost, 24}, std::pair{kLow, 4}}) {
            scene.things = {{model, 4, 4}, {kWall, 4, 4, -60}, behind(kWall, 1, 0, -60)};
            scene.changes++;
            scene.eye = about(quarter * kQuarter, 20, high + 20);
            scene.eye->up = -kQuarter / 2;
            const Sight seen = anew(scene);
            const Falling falling{{256, 256, 256}, 256, (high - 1) / kBlockVoxels, 255};
            std::array<int, 2> many{};
            for (int i = 0; i < 24 * 16; i++) {
                const auto there = seen.at(i % 24 - 12, i / 24 - 8);
                for (const bool edge : {false, true}) many.at(edge ? 1 : 0) += there == shows(lit(own, kSolid, kTop, falling, edge), kRimmed, edge) || there == shows(lit(own, kSolid, kTop, falling, edge), kTop, edge) ? 1 : 0;
            }
            CHECK(many[1] > 20 && many[0] > 2 * many[1] && many[0] < 4 * many[1]);
        }
    }
}

// A mark colours all of its cell that lies in the ground, on every side, and nothing that stands
// there; and where no ground is, it shows on dark glass.
TEST(Marked) {
    Scene scene;
    scene.models = {Pool::made({{0, 32, 0, 24}})};
    const Color green{0, 255, 0};
    Tracer tracer;
    // The middle of a picture, with the mark and without it. (No other change is told of.)
    auto marked = [&](const std::vector<Placed> &things, Point cell = {4, 4}) {
        scene.things = things;
        scene.changes++;
        scene.marks.clear();
        const auto plain = sight(tracer, scene).at(0, 0);
        scene.marks = {{cell.x, cell.y, {255, 0, 0}}};
        const auto other = sight(tracer, scene).at(0, 0);
        scene.marks[0].color = green;
        const auto with = sight(tracer, scene).at(0, 0);
        CHECK((other == with) == (with == plain));
        scene.marks.clear();
        CHECK(sight(tracer, scene).at(0, 0) == plain);
        return std::pair{plain, with};
    };
    for (int quarter = 0; quarter < 4; quarter++) {
        for (const int z : {-4, -3, 0, 6}) {
            scene.eye = about(quarter * kQuarter, 60, z + 0.5);
            const auto [wall, shines] = marked({{0, 4, 4, -kUnder}});
            CHECK(wall == lit({200, 100, 50}, kSolid, front(quarter), {{256, 256, 256}, 256, z < 0 ? -1 : z / kBlockVoxels, 255}) && shines == lucerna::marked(wall, green));
        }
        const auto [stands, same] = marked({{0, 4, 4, 1 - kUnder}});
        CHECK(stands == same);
        const auto [there, elsewhere] = marked({{0, 4, 4, -kUnder}}, {4 + ahead(quarter).y, 4 + ahead(quarter).x});
        CHECK(there == elsewhere);
    }
    scene.eye = kOver;
    const auto [nothing, pane] = marked({});
    const auto [deep, through] = marked({{0, 4, 4, -40}});
    CHECK(pane[1] > nothing[1] + 20 && pane[1] > 2 * pane[0]);
    for (std::size_t c = 0; c < 3; c++) CHECK(std::abs(through[c] - pane[c] - (deep[c] - nothing[c]) * (256 - kVeil) / 256) <= 2);
}

// Water shows from right above as it does from afar where it is calm: what is under it by how deep
// that is, and by what the water lets through there.
TEST(Depths) {
    Pool pool;
    Tracer tracer;
    pool.scene.eye = kOver;
    for (const auto &[water, face, darker] : {std::tuple{Pool::kWater, -1, 0.0F}, std::tuple{Pool::kWater, -1, 0.1F}, std::tuple{Pool::kHigher, 5, 0.1F}}) {
        for (const Point at : pool.scene.water.area()) pool.scene.water.at(at) = {0.3F + 0.05F * static_cast<float>(at.x) - darker, 0.9F - 0.07F * static_cast<float>(at.y), 0.5F};
        const Pool::Pixels afar = pool.shows({Pool::kBed, water});
        const Sight seen = sight(tracer, pool.scene);
        std::set<int> tones;
        eachPixel([&](int right, int down) {
            // (Well off the banks, which take light from both, but not alike.)
            const Point voxel = over(right, down, face);
            if (std::abs(voxel.x - kMiddle) > 48 || std::abs(voxel.y - kMiddle) > 48) return;
            CHECK(std::abs(Pool::red(afar, fromAfar(voxel, face)) - seen.at(right, down)[0]) <= 1);
            tones.insert(seen.at(right, down)[0]);
        });
        CHECK(tones.size() > 10);
    }
    // Where nothing is under it, it goes down to the earth.
    pool.scene.water.fill({0.5F, 0.5F, 0.5F});
    pool.shows({Pool::kWater});
    const Tone own = lit({100, 50, 25}, kGlass, kTop, {{256, 256, 256}, 256, 0, 255});
    CHECK(std::abs(anew(pool.scene).at(0, 0)[0] - own[0] * (kEarth + 5) / (kEarth + 11)) < 2);
}

// It mirrors what stands about, as far under its face as that is over it, and the more the flatter
// it is looked at; but not what is only felt, or glass.
TEST(Mirrored) {
    Pool pool;
    pool.look = Look::kMemory;
    const std::vector<int> water{Pool::kBed, Pool::kWater};
    constexpr int kFace = -1;
    const Scene &scene = pool.scene;
    // What is remembered has one tone on all sides of a kind, wherever it is.
    auto side = [&](const Tone &own, int face) { return shared(remembered(own, scene.dark), kFaces[static_cast<std::size_t>(face)]); };
    const Tone own{200, 100, 50};
    Scene empty;
    empty.eye = Eye{};
    const std::array<int, 3> nothing = anew(empty).at(0, 0);
    int met = 0, others = 0;
    std::set<std::uint32_t> shares;
    for (int i = 0; i < 12; i++) {
        const int quarter = i % 4;
        const Point way = ahead(quarter);
        const Placed post{Pool::kPost, 4 + way.x, 4 + way.y, 4 + i, 0, 0, Look::kMemory};
        Eye eye = about(quarter * kQuarter + (i - 6) / 40.0, 70, 12 + 8 * (i % 5));
        eye.up = -0.1 * (i % 5) - 0.1;
        auto with = [&](const std::vector<Placed> &things) {
            pool.shows(water, things);
            pool.scene.eye = eye;
            return anew(pool.scene);
        };
        const Sight still = with({}), seen = with({post});
        const std::set<Where> all = voxels(scene, 1);
        Placed felt = post, glass = post;
        felt.look = Look::kFelt;
        glass.model = Pool::kWeed;
        const Sight unseen = with({felt}), clear = with({glass});
        const Place from{eye.x, eye.y, eye.z}, under{eye.x, eye.y, 2 * kFace - eye.z};
        eachPixel([&](int right, int down) {
            const Place to = toward(eye, right, down);
            const double far = (kFace - eye.z) / to[2];
            const Place at = along(from, to, far);
            if (far < 0 || std::abs(at[0] - kMiddle) > 79 || std::abs(at[1] - kMiddle) > 79 || until(all, from, to) < far) return;
            // The water there by itself, and what the eye would see from under it.
            const Point voxel{static_cast<int>(std::floor(at[0])), static_cast<int>(std::floor(at[1]))};
            const Wave wave = waveAt(voxel.x, voxel.y, kFace - 1, {});
            const Place through{voxel.x + 0.5 + wave.aside / 2.0, voxel.y + 0.5 - wave.aside / 2.0, kFace};
            Place up{through[0] - under[0], through[1] - under[1], through[2] - under[2]};
            const double length = std::hypot(up[0], up[1], up[2]);
            for (double &part : up) part /= length;
            const double flat = 1 - up[2];
            const double share = flat * flat * flat;
            CHECK(unseen.at(right, down) == still.at(right, down) && clear.at(right, down) == still.at(right, down));
            const double reached = until(all, through, up);
            if (reached == kNever) {
                others += seen.at(right, down) == still.at(right, down) ? 0 : 1;
                return;
            }
            // (Its front has one tone, and its sides and its foot have others.)
            const Place on = along(through, up, reached);
            const double back = (on[0] - kMiddle) * way.x + (on[1] - kMiddle) * way.y;
            if (std::abs(back - (kCellVoxels - 2)) > 0.01) return;
            met++;
            shares.insert(static_cast<std::uint32_t>(share * 20));
            for (std::size_t c = 0; c < 3; c++) others += std::abs(seen.at(right, down)[c] - still.at(right, down)[c] - (side(own, front(quarter))[c] - nothing[c]) * share) <= 2 ? 0 : 1;
        });
    }
    CHECK(met > 500 && others < met / 50 && shares.size() > 5);
    // The sides of one that is higher than its banks mirror nothing.
    pool.scene.water.fill({0.5F, 0.5F, 0.5F});
    pool.shows({Pool::kBed, Pool::kHigher});
    pool.scene.eye = about(0, 100, 4.5);
    CHECK(std::abs(anew(pool.scene).at(0, 0)[0] - side({100, 50, 25}, kFromX)[0] * (kEarth + 5) / (kEarth + 11)) < 2);
}

// A ring runs on the water that it begins on, over all cells of that, and stirs what it mirrors;
// while one does the picture is painted again at each tick, and else it is not.
TEST(Stirred) {
    Pool pool;
    const Ring ring{4, 4, 1, 10, 0};
    // Where rings that have run for so long change the picture from right above, by how far off
    // the middle that is.
    auto changes = [&](const std::vector<int> &layers, const std::vector<Ring> &rings, long tick, const std::vector<Placed> &things = {}) {
        pool.shows(layers, things);
        pool.scene.eye = kOver;
        Tracer tracer;
        const Sight still = sight(tracer, pool.scene, tick);
        pool.scene.rings = rings;
        pool.scene.changes++;
        const Sight now = sight(tracer, pool.scene, tick);
        std::vector<Point> all;
        eachPixel([&](int right, int down) {
            if (now.at(right, down) != still.at(right, down)) all.push_back(over(right, down, 0) - Point{static_cast<int>(kMiddle), static_cast<int>(kMiddle)});
        });
        return all;
    };
    const std::vector<int> water{Pool::kBed, Pool::kWater};
    const std::vector<Point> all = changes(water, {ring}, 18);
    // (Its front is 25 voxels out by then.)
    std::set<std::pair<bool, bool>> quarters;
    for (const Point at : all) {
        CHECK(std::abs(std::hypot(at.x, at.y) - 25) < 3);
        quarters.insert({at.x > 0, at.y > 0});
    }
    CHECK(all.size() > 60 && quarters.size() == 4);
    CHECK(changes(water, {ring}, 9).empty() && changes(water, {ring}, 40).empty() && changes({Pool::kBed}, {ring}, 18).empty());
    // (Nor is there any before its time where it begins farther out.)
    CHECK(changes(water, {{4, 4, 1, 10, 0, 24}}, 9).empty() && !changes(water, {{4, 4, 1, 10, 0, 24}}, 10).empty());
    CHECK(changes({Pool::kBed}, {ring}, 18, {{Pool::kHigher, 4, 4}}).empty());
    // Of two waters on a cell it is on the highest that has a bed, whatever hangs over that.
    const std::size_t pond = changes({Pool::kPond}, {ring}, 18).size();
    CHECK(pond > 60 && changes({Pool::kBed, Pool::kWater, Pool::kPond}, {ring}, 18).size() == pond && changes({Pool::kPond, Pool::kBed, Pool::kWater}, {ring}, 18).size() == pond);
    CHECK(changes({Pool::kPond, Pool::kPane}, {ring}, 18).size() > pond / 2 && changes({Pool::kPond, Pool::kWeed}, {ring}, 18).size() > pond * 3 / 4);
    // The face of one is the highest glass of it, and glass that stands there is none.
    pool.scene.models.push_back(Pool::made({{0, 32, 3, 11}}, true));
    CHECK(changes({Pool::kBed, static_cast<int>(pool.scene.models.size()) - 1}, {ring}, 18) == all && changes(water, {ring}, 18, {{Pool::kWeed, 4, 4}}) == all);
    // It neither climbs to a higher one beside it, nor falls.
    std::vector<Placed> step;
    for (int y = 2; y < 7; y++) step.push_back({Pool::kHigher, 5, y, -kUnder});
    for (const Point at : changes(water, {ring}, 18, step)) CHECK(at.x < 18);
    // (From right above each is over 16 of the middle.)
    Ring there = ring;
    there.x = 5;
    for (const Point at : changes(water, {there}, 18, step)) CHECK(at.x > 14);

    // What it has just run over is not mirrored as it was.
    pool.look = Look::kMemory;
    pool.shows(water, {{Pool::kPost, 5, 4, 8, 0, 0, Look::kMemory}}, {ring});
    pool.scene.eye = about(0, 70, 30);
    pool.scene.eye->up = -0.3;
    Tracer tracer;
    const Sight still = sight(tracer, pool.scene);
    int behind = 0;
    for (long tick = 1; tick < 40; tick++) {
        const bool runs = tracer.paint(pool.scene, Sight::kWide, Sight::kHigh, tick);
        // (As one ends all is calm again.)
        CHECK(runs == (tick >= 10 && tick <= 25));
        CHECK(!tracer.paint(pool.scene, Sight::kWide, Sight::kHigh, tick));
        const std::vector<std::uint32_t> now = tracer.picture().pixels();
        CHECK(now == anew(pool.scene, tick).pixels && (now == still.pixels) == (tick < 10 || tick >= 25));
        for (std::size_t i = 0; i < now.size(); i++) behind += (now[i] >> 16 & 255) + 5 < (still.pixels[i] >> 16 & 255) ? 1 : 0;
    }
    CHECK(behind > 50);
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
    // (All of it is higher, and nothing else is otherwise.)
    scene.heights = {9, 9, 4};
    for (Placed &thing : scene.things) std::tie(thing.z, thing.ground) = std::pair{thing.z + 4, 4};
    scene.changes++;
    CHECK(painted(4) && !painted(4));
    scene.things.pop_back();
    scene.changes++;
    CHECK(painted(4) && !painted(4));
    scene.things.clear();
    scene.changes++;
    CHECK(painted(4) && !painted(4));
    for (const double time : {0.5, 0.8}) {
        scene.time = time;
        scene.changes++;
        CHECK(painted(4) && !painted(4));
    }
}

// Whatever comes, goes or is raised, however far toward the sun, its shade is there at once.
TEST(Shaded) {
    Dice dice;
    Scene scene;
    scene.models = {Pool::made({{0, 32, 0, 12}}), Pool::made({{10, 12, 0, 20}}), Pool::made({{6, 20, 0, 60}}), Pool::made({{2, 28, 40, 44}}), Pool::made({{4, 8, 0, 8}, {20, 8, 30, 50}}), Pool::made({{0, 32, 0, 52}}), Pool::made({{8, 16, 0, 52}}), Pool::made({{0, 32, 40, 52}})};
    constexpr int kLevel = 24, kPosts = 20;
    scene.heights = {kLevel, kLevel, 0};
    for (const Point at : Area{0, 0, kLevel, kLevel}) scene.things.push_back({0, at.x, at.y, -kUnder});
    // (Some of it on rock, whole or with holes in it, which goes on under that where it is high.)
    for (const Point at : Area{0, 0, kLevel, kLevel}) scene.things.push_back({5 + dice.next(3), at.x, at.y, -kEarth});
    for (int i = 0; i < kPosts; i++) scene.things.push_back({1 + i % 4, dice.next(kLevel), dice.next(kLevel), 0, 0, 0, Look::kLit, -1, dice.next(40) - 20, dice.next(40) - 20});
    scene.eye = Eye{12 * kCellVoxels, 12 * kCellVoxels, 800, 0, -kQuarter, 2 * std::atan(0.5)};
    Tracer kept;
    std::set<std::vector<std::uint32_t>> all;
    for (int i = 0; i < 90; i++) {
        if (i % 15 == 0) scene.time = i == 0 ? 0.3 : dice.next(1000) / 1000.0;
        Placed &post = scene.things[scene.things.size() - kPosts + static_cast<std::size_t>(dice.next(kPosts))];
        const Point cell{post.x, post.y};
        switch (i % 5) {
            case 0:
                post.model = 1 + post.model % 4;
                break;
            case 1:
                post.turn = (post.turn + 1) % 4;
                break;
            case 2:
                std::tie(post.x, post.y) = std::pair{dice.next(kLevel), dice.next(kLevel)};
                std::tie(post.z, post.ground) = std::pair{scene.high({post.x, post.y}), scene.high({post.x, post.y})};
                break;
            default: {
                // Its cell is raised, with all that is on it, or the ground by itself.
                const int high = dice.next(20) * kBlockVoxels, up = high - scene.heights.at(cell);
                scene.heights.at(cell) = high;
                for (Placed &thing : scene.things) {
                    if (Point{thing.x, thing.y} != cell) continue;
                    thing.ground = high;
                    if (i % 5 == 3) thing.z += up;
                }
            }
        }
        scene.changes++;
        const Sight seen = sight(kept, scene);
        CHECK(seen.pixels == anew(scene).pixels);
        all.insert(seen.pixels);
    }
    CHECK(all.size() > 60);

    // Through a hole in the earth one may see deeper than light comes: behind a thin pillar there is
    // another, and something before the sun that is too low to take light from what is higher up.
    scene.models = {Pool::made({{0, 32, 0, 12}}), Pool::made({{8, 16, 0, 52}}), Pool::made({{0, 8, 0, 52}}), Pool::made({{4, 24, 0, 26}})};
    scene.set++;
    scene.things.clear();
    for (const Point at : Area{0, 0, kLevel, kLevel}) {
        const int high = scene.heights.at(at) = at.x < 10 ? 80 : 0;
        scene.things.push_back({0, at.x, at.y, high - kUnder});
        if (high > 0) scene.things.push_back({at.x == 9 ? 2 : 1, at.x, at.y, high - kEarth});
    }
    for (Placed &thing : scene.things) thing.ground = scene.high({thing.x, thing.y});
    scene.time = 0.27;
    scene.eye = Eye{11.5 * kCellVoxels, 12.5 * kCellVoxels, 8, 2 * kQuarter, 0, 2 * std::atan(0.25)};
    scene.changes++;
    sight(kept, scene);
    for (int y = 8; y < 16; y++) scene.things.push_back({3, 12, y});
    scene.changes++;
    CHECK(sight(kept, scene).pixels == anew(scene).pixels);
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
    scene.models.push_back(Pool::made({{0, 32, 9, 10}}, true));
    scene.models.push_back(Pool::made({{4, 12, 0, 1}}, false, "\x20\xff\x40\xff"));
    for (Model &model : scene.models) model.casts = true;
    for (std::size_t i = 0; i < strewnThings; i += 5) scene.things[i].look = Look::kMemory;
    for (int i = 0; i < 400; i++) scene.things.push_back({12, 1 + i % 20, 1 + i / 20, std::abs(i % 20 - 4) < 3 && std::abs(i / 20 - 4) < 2 ? -22 : -12});
    for (int i = 0; i < 15; i++) scene.things.push_back({16, 3 + i % 5, 4 + i / 5, -12});
    for (int i = 0; i < 20; i++) scene.things.push_back({i == 9 ? 14 : 15, 1 + i, 9, -12});
    scene.things.push_back({13, 4, 4});
    scene.opaque = Field{22, 22};
    for (int i = 1; i < 21; i++) scene.opaque.at(i, 9) = i == 10 ? 0 : 1;
    scene.light = {22, 22, {0.9F, 0.8F, 0.7F}};
    scene.water = {22, 22, {0.4F, 0.6F, 0.8F}};
    scene.heights = {60, 60, 0};
    scene.rings = {{5, 5, 1, 0, 24}, {3.25, 4, 0.7, 5, 30}};
    scene.lamps = {hung(scene.opaque, {{5, 2}, 6, {255, 200, 150}}), hung(scene.opaque, {{2, 7}, 4, {150, 200, 255}})};
    scene.eye = Eye{144, 20, 40, 1.25, -0.25, 1};
    Tracer kept, elsewhere;
    std::set<std::vector<std::uint32_t>> all;
    for (int i = 0; i < 60; i++) {
        Placed &goes = scene.things.back();
        goes.dx += 3;
        if (goes.dx > 15) std::tie(goes.x, goes.dx) = std::pair{goes.x % 8 + 1, goes.dx - 32};
        goes.turn = i / 5 % 4;
        goes.z = i / 3 % 4 * 3;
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
        if (i % 8 == 6) scene.water.at(3 + i % 5, 5) = {0.8F, 0.3F, 0.5F};
        if (i % 5 == 3) scene.time = i % 4 == 0 ? std::nullopt : std::optional(dice.next(100) / 100.0);
        if (i % 3 == 0) scene.marks = {{1 + dice.next(8), 2 + dice.next(6), {0, static_cast<std::uint8_t>(200 + i % 2), 0}}};
        Placed &floor = scene.things[strewnThings + static_cast<std::size_t>(42 + i / 4 % 5 + i / 20 * 20)];
        std::tie(floor.stain, floor.stainTurn) = std::pair{17, i % 8};
        if (i == 40) {
            std::swap(scene.models[13], scene.models[3]);
            scene.set++;
        }
        scene.changes++;
        const Sight seen = sight(kept, scene, i);
        CHECK(!kept.paint(scene, Sight::kWide, Sight::kHigh, i));
        // (It is no other picture where something has changed, but nothing that shows.)
        scene.changes++;
        CHECK(!kept.paint(scene, Sight::kWide, Sight::kHigh, i));
        CHECK(seen.pixels == anew(scene, i).pixels);
        CHECK(seen.pixels == sight(elsewhere, moved(scene, somewhere(i), (i * 7 % 30 - 10) * kBlockVoxels), i).pixels);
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
    // Or as what casts it rises.
    for (int i = 0; i < 24; i++) {
        pool.scene.things[0].z = i;
        pool.scene.changes++;
        CHECK(sight(kept, pool.scene).pixels == anew(pool.scene).pixels);
    }
    pool.scene.things[0].z = 0;
    // So it does for as long as anything casts it.
    for (int i = 0; i < 400; i++) CHECK((ground(kept, i % 2 == 0 ? dark : lit) < least) == (i % 2 == 0));
    // However often the light changes, an edge has the tone of one only while something is behind it.
    scene.models = {Pool::made({{14, 4, 0, 24}}), Pool::made({{0, 32, 0, 60}})};
    scene.set++;
    scene.lamps.clear();
    scene.marks.clear();
    scene.rings.clear();
    scene.eye = about(0, 52, 24.5);
    for (int i = 0; i < 256; i++) {
        scene.light.fill({1, static_cast<float>(i) / 256, 0.5F});
        for (const int behind : {7, 99}) {
            scene.things = {{0, 4, 4}, {1, behind, 4}};
            scene.changes++;
            const Sight seen = sight(kept, scene);
            if (i % 16 == 15) CHECK(seen.pixels == anew(scene).pixels);
        }
    }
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
        const std::vector<Placed> low = scene.things;
        if (round % 2 == 1) raise(scene, dice);
        // (Something else may come to lie there.)
        for (const std::size_t lie : {scene.things.size() / 2, scene.things.size()}) {
            scene.piles.fill({});
            std::vector<Point> cells;
            for (std::size_t i = 0; i < lie; i++) {
                cells.emplace_back(low[i].x, low[i].y);
                scene.piles.at(cells.back()).push_back(low[i]);
            }
            const std::set<Where> all = voxels(scene, lie);
            for (int i = 0; i < 400; i++) {
                const Where &near = *std::next(all.begin(), dice.next(static_cast<int>(all.size())));
                const Where at{near[0] + 2 - dice.next(20), near[1] + 2 - dice.next(20), near[2] + 2 - dice.next(36)};
                const int wide = 1 + dice.next(14), high = 1 + dice.next(30);
                const bool fits = std::none_of(all.begin(), all.end(), [&](const Where &voxel) {
                                      return voxel[0] >= at[0] && voxel[0] < at[0] + wide && voxel[1] >= at[1] && voxel[1] < at[1] + wide && voxel[2] >= at[2] && voxel[2] < at[2] + high;
                                  }) &&
                                  std::none_of(cells.begin(), cells.end(), [&](Point cell) {
                                      return at[0] + wide > cell.x * kCellVoxels && at[0] < (cell.x + 1) * kCellVoxels && at[1] + wide > cell.y * kCellVoxels && at[1] < (cell.y + 1) * kCellVoxels && at[2] < scene.high(cell) - kEarth;
                                  });
                CHECK(ground.fits(scene, at, wide, high) == fits);
                fitted += fits ? 1 : 0;
            }
            for (int i = 0; i < 100; i++) {
                const Place from{dice.near(330), dice.near(330), dice.near(round % 2 == 1 ? 160 : 60) - 20};
                const Place way = someWay(dice, from, all);
                const double far = 20 + dice.near(200);
                const double free = ground.free(scene, from, along(from, way, far)) * far;
                const Place at = along(from, way, free + 0.001);
                const double earth = deep(scene, cells, from, way, kEarth).first;
                CHECK(free < until(all, from, way) + 0.01 && free < earth + 0.01 && (free >= far || free > earth - 0.01 || all.contains({static_cast<int>(std::floor(at[0])), static_cast<int>(std::floor(at[1])), static_cast<int>(std::floor(at[2]))})));
                stopped += free < far ? 1 : 0;
            }
        }
    }
    CHECK(fitted > 2000 && fitted < 5000 && stopped > 200 && stopped < 1400);

    // What stops them is what shows, also of things that lie farther up or down than that.
    Crew crew;
    int stops = 0, passes = 0;
    for (int round = 0; round < 6; round++) {
        Ground ground;
        Volume volume;
        Scene scene = strewn(dice);
        scene.piles = {10, 10};
        for (Placed &thing : scene.things) {
            std::tie(thing.dx, thing.dy, thing.z) = std::tuple{0, 0, dice.next(257) - 128};
            scene.piles.at({thing.x, thing.y}).push_back(thing);
        }
        if (round % 2 == 1) raise(scene, dice);
        volume.fill(scene, {5, 5}, 0, crew);
        const Point corner = volume.corner();
        for (const Where &voxel : voxels(scene, scene.things.size())) {
            for (int up = -1; up <= 1; up++) {
                const Where at{voxel[0], voxel[1], voxel[2] + up};
                if (at[2] < scene.high({at[0] >> 5, at[1] >> 5}) - kEarth) continue;
                const bool solid = volume.solid(at[0] - corner.x * kCellVoxels, at[1] - corner.y * kCellVoxels, at[2]);
                CHECK(ground.fits(scene, at, 1, 1) != solid);
                (solid ? stops : passes)++;
            }
        }
    }
    CHECK(stops > 2000 && passes > 2000);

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

// A script asks for cells and for parts of them, of a body by its middle; and it says what
// time of the day it is.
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
voxel.sky(0.25);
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
    CHECK(script.error().empty() && script.scene().time == 0.25);
}
