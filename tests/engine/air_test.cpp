// The sky over a scene of voxels by day and by night, and the light that falls from it.
#include "voxel/air.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <set>
#include <tuple>
#include <utility>
#include <vector>

#include "test.hpp"
#include "voxel/scene.hpp"

using namespace lucerna;

namespace {

std::array<int, 3> parts(std::uint32_t color) { return {static_cast<int>(color >> 16 & 255), static_cast<int>(color >> 8 & 255), static_cast<int>(color & 255)}; }
int sum(std::uint32_t color) {
    const auto [red, green, blue] = parts(color);
    return red + green + blue;
}
// A way so far round from x to y, and so high.
std::array<float, 3> way(double turn, double up) { return {static_cast<float>(std::cos(turn) * std::cos(up)), static_cast<float>(std::sin(turn) * std::cos(up)), static_cast<float>(std::sin(up))}; }

constexpr double kQuarter = std::numbers::pi / 2;
constexpr double kDawn = 0.25, kNoon = 0.5, kDusk = 0.75;

// The place where the sky is brightest, but for the stars: which way round it is, and how high.
std::array<double, 2> brightest(const Air &air) {
    std::array<double, 2> best{};
    int most = 0;
    for (int i = 0; i < 180 * 45; i++) {
        const double turn = (i % 180 - 90) * kQuarter / 45, up = (i / 180 + 0.5) * kQuarter / 45;
        int bright = 0;
        for (int j = 0; j < 9; j++) bright += sum(air.sky(way(turn + (j % 3 - 1) * 0.03 / std::cos(up), up + (j / 3 - 1) * 0.03)));
        if (bright > most) std::tie(most, best) = std::tuple{bright, std::array{turn, up}};
    }
    return best;
}

double dot(const std::array<float, 3> &one, const std::array<float, 3> &other) { return one[0] * other[0] + one[1] * other[1] + one[2] * other[2]; }

// The ways to all squares of the sky where more shows than that itself, and what does.
std::vector<std::pair<std::array<float, 3>, std::uint32_t>> drawn(const Air &air) {
    constexpr int kWide = 256;
    std::vector<std::pair<std::array<float, 3>, std::uint32_t>> all;
    for (int i = 0; i < 6 * kWide * kWide; i++) {
        const int side = i / kWide / kWide;
        const float across = (static_cast<float>(i % kWide) + 0.5F) * 2 / kWide - 1, down = (static_cast<float>(i / kWide % kWide) + 0.5F) * 2 / kWide - 1, out = side < 3 ? 1.0F : -1.0F;
        std::array<float, 3> way = side % 3 == 0 ? std::array{out, across, down} : side % 3 == 1 ? std::array{across, out, down}
                                                                                                 : std::array{across, down, out};
        const float far = static_cast<float>(std::hypot(way[0], way[1], way[2]));
        for (float &part : way) part /= far;
        // (What is so far off shows as the sky does there.)
        const std::uint32_t tone = air.sky(way);
        if (sum(tone) > sum(air.far(0, {way[0] * 1e6F, way[1] * 1e6F, way[2] * 1e6F})) + 3) all.emplace_back(way, tone);
    }
    return all;
}

}  // namespace

// The sun comes up where x is largest, stands highest where y is, and goes down on the other side;
// and the moon takes its way at night.
TEST(Goes) {
    for (const double late : {0.0, 0.5}) {
        const auto [round, high] = brightest(Air(kNoon + late));
        CHECK(std::abs(round - kQuarter) < 0.1 && high > 0.9 && high < 1.2);
        const auto [rises, low] = brightest(Air(kDawn + 0.07 + late));
        CHECK(std::abs(rises - 0.22) < 0.1 && std::abs(low - 0.38) < 0.1);
        const auto [sets, down] = brightest(Air(kDusk - 0.07 + late));
        CHECK(std::abs(sets - 2 * kQuarter + 0.22) < 0.1 && std::abs(down - 0.38) < 0.1);
    }
}

// By day the sky is blue, and deeper so the higher it is; a low sun makes it red about there, and
// less so right opposite. At night it is dark.
TEST(Looks) {
    const Air noon(kNoon), dusk(kDusk), night(kNoon + 0.5);
    const auto north = parts(noon.sky(way(-kQuarter, 0.8))), edge = parts(noon.sky(way(-kQuarter, 0.02)));
    CHECK(north[2] > north[1] && north[1] > north[0] && edge[0] > north[0] && edge[2] - edge[0] < north[2] - north[0]);
    const auto there = parts(dusk.sky(way(kQuarter * 2 + 0.2, 0.02))), high = parts(dusk.sky(way(0, 1.2)));
    CHECK(there[0] > there[1] && there[1] > there[2] && there[0] - there[2] > 100 && high[2] >= high[0] - 10);
    const Air late(kDusk + 0.03);
    CHECK(sum(late.sky(way(0.2, 0.02))) + 60 < sum(late.sky(way(kQuarter * 2 + 0.2, 0.02))));
    int dark = 0, lit = 0;
    for (int i = 0; i < 360 * 60; i++) {
        const auto at = way(i % 360 * kQuarter / 90, (i / 360 + 20) * kQuarter / 90);
        dark += sum(night.sky(at));
        lit += sum(noon.sky(at));
    }
    CHECK(dark * 3 < lit);
}

// The sky is made of squares, each of one tone. By day there is the sun on it, a white round, and
// at night the moon, with a few dark places, and stars all over it, each of them in one square.
TEST(Squares) {
    const std::array<float, 3> high = way(kQuarter, kQuarter - 0.5);
    const double edge = std::cos(0.07);
    const auto noon = drawn(Air(kNoon));
    CHECK(noon.size() > 200 && noon.size() < 400);
    for (const auto &[way, tone] : noon) CHECK(tone == 0xffffffffU && dot(way, high) > edge);
    // (It goes over them from one to the next, and not between: it is over four of them here.)
    std::set<std::vector<std::pair<std::array<float, 3>, std::uint32_t>>> suns;
    for (int i = 0; i < 40; i++) suns.insert(drawn(Air(kNoon + i / 10000.0)));
    CHECK(suns.size() > 2 && suns.size() < 6);
    for (const double time : {0.0, 0.01, 0.9}) {
        const Air night(time);
        const auto at = time == 0 ? high : night.toward();
        int stars = 0;
        std::array<int, 2> many{};              // Of the moon, what is bright and what is dark,
        std::array<double, 2> right{}, over{};  // and how far to the right and up these are in all.
        for (const auto &[way, tone] : drawn(night)) {
            CHECK(way[2] > 0);
            if (dot(way, at) > edge) {
                const std::size_t sea = sum(tone) < 740 ? 1 : 0;
                many[sea]++;
                right[sea] += way[1] * at[0] - way[0] * at[1];
                over[sea] += way[2];
            } else {
                stars++;
            }
            for (const float off : {-0.45F, 0.45F}) {
                const float most = std::max({std::abs(way[0]), std::abs(way[1]), std::abs(way[2])}) / 128;
                std::array<float, 3> beside = way;
                for (float &part : beside) part += std::abs(part) > 127.9F * most ? 0 : off * most;
                CHECK(night.sky(beside) == tone);
            }
        }
        CHECK(many[1] > 50 && many[0] > many[1] && many[0] + many[1] < 700 && stars > 500 && stars < 900);
        CHECK(right[1] / many[1] < right[0] / many[0] - 0.003 && over[1] / many[1] > over[0] / many[0] + 0.003);
    }
}

// A side takes the more light, the more it looks to the sun, and what is in the shade that of the
// sky, as much as it is open to that. By day a lamp hardly counts, and at night it does.
TEST(Falls) {
    const Air noon(kNoon), early(kDawn + 0.05), night(kNoon + 0.5);
    auto light = [](const Air &air, int face, bool lit, int open = Air::kOpen) {
        const auto &all = air.light(static_cast<std::size_t>(face), lit, open);
        return all[0] + all[1] + all[2];
    };
    for (const Air *air : {&noon, &early, &night}) {
        for (int face = 0; face <= kRimmed; face++) {
            for (int open = 1; open <= Air::kOpen; open++) CHECK(light(*air, face, false, open) > light(*air, face, false, open - 1) && light(*air, face, true, open) >= light(*air, face, false, open));
        }
        CHECK(light(*air, kTop, true) > light(*air, kTop, false) && light(*air, kRimmed, true) > light(*air, kTop, true) && light(*air, kBottom, true) == light(*air, kBottom, false));
    }
    CHECK(light(noon, kToY, true) > light(noon, kToY, false) && light(noon, kFromY, true) == light(noon, kFromY, false));
    CHECK(light(early, kToX, true) > light(early, kTop, true) && light(early, kFromX, true) == light(early, kFromX, false));
    CHECK(light(night, kTop, true) * 2 < light(noon, kTop, true) && noon.lamps() < 10 && night.lamps() > 80);
}

// A shade goes the way the light comes, and is never too long. (At the edge of the world it would be
// so for ever.)
TEST(Shades) {
    for (int i = 0; i < 100; i++) {
        const auto [x, y, up] = Air(i / 100.0).toward();
        CHECK(std::abs(std::hypot(x, y, up) - 1) < 1e-5 && std::hypot(x, y) < up * (Air::kLongest + 0.01));
        CHECK(i % 50 == 25 || ((x > 0) == (i % 50 > 25 || i == 0) || std::abs(x) < 1e-3));
    }
}

// All of that goes on evenly, a whole day long.
TEST(Evenly) {
    constexpr int kSteps = 1440;
    Air last(-1.0 / kSteps);
    double most = 0;
    for (int i = 0; i < kSteps; i++) {
        const Air now(static_cast<double>(i) / kSteps);
        // (So many parts of it is one step, but for two that are hardly any light.)
        auto near = [&](int one, int other) { most = std::max(most, (std::abs(one - other) - 2.0) / std::max(one, other)); };
        near(now.lamps(), last.lamps());
        for (std::size_t face = 0; face <= kRimmed; face++) {
            for (const bool lit : {false, true}) {
                for (std::size_t c = 0; c < 3; c++) near(now.light(face, lit, Air::kOpen)[c], last.light(face, lit, Air::kOpen)[c]);
            }
        }
        // (What is so far off is the sky there alone, without the stars.)
        for (int j = 0; j < 8; j++) {
            const std::array<float, 3> off{static_cast<float>(std::cos(j * kQuarter / 2) * 2000), static_cast<float>(std::sin(j * kQuarter / 2) * 2000), static_cast<float>(j % 3) * 300};
            for (std::size_t c = 0; c < 3; c++) near(parts(now.far(0, off))[c], parts(last.far(0, off))[c]);
        }
        last = now;
    }
    CHECK(most > 0 && most < 0.1);
}

// What is near shows as it is, and the farther off something is, the more as the sky does behind it.
TEST(Fades) {
    const Air air(kNoon);
    const std::uint32_t own = 0xff804020U;
    CHECK(air.far(own, {20, 30, 5}) == own);
    int last = 0;
    for (int far = 0; far < 1000; far += 20) {
        const std::array<float, 3> off{static_cast<float>(far), 0, 0};
        const int now = parts(air.far(own, off))[2];
        CHECK(now >= last);
        last = now;
    }
    const std::array<float, 3> end{(kFarthest - 1) * kCellVoxels, 0, 0};
    CHECK(air.far(own, end) == air.far(0, end));
    for (std::size_t c = 0; c < 3; c++) CHECK(std::abs(parts(air.far(own, end))[c] - parts(air.sky(way(0, 0.001)))[c]) < 10);
}
