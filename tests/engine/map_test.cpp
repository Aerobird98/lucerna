// What a game asks of a map: a dungeon, ways, sight, light and chance.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/cells.hpp"
#include "core/color.hpp"
#include "core/dungeon.hpp"
#include "core/noise.hpp"
#include "core/rng.hpp"
#include "core/sight.hpp"
#include "core/ways.hpp"
#include "test.hpp"

using namespace lucerna;

// The cells of a rectangle, and what of it lies in a map.
TEST(Cells) {
    auto cells = [](Area area) {
        std::vector<Point> found;
        for (Point at : area) found.push_back(at);
        return found;
    };
    CHECK((cells({2, 3, 2, 2}) == std::vector<Point>{{2, 3}, {3, 3}, {2, 4}, {3, 4}}));
    CHECK(cells({0, 0, 0, 5}).empty() && cells({0, 0, 5, 0}).empty() && cells({4, 4, -3, 2}).empty() && cells({4, 4, 2, -3}).empty());
    CHECK((Area{2, 3, 2, 2}.has({3, 4}) && !Area{2, 3, 2, 2}.has({4, 4}) && !Area{2, 3, 2, 2}.has({1, 3})));
    const Field map(4, 3);
    CHECK(cells(map.area()).size() == 12);
    CHECK((cells(map.part(-2, 1, 4, 9)) == std::vector<Point>{{0, 1}, {1, 1}, {0, 2}, {1, 2}}));
    CHECK(cells(map.part(7, 7, 2, 2)).empty() && cells(map.part(1, 1, -1, 2)).empty());
    constexpr int kMost = std::numeric_limits<int>::max();
    CHECK(cells(map.about({0, 0}, 1)).size() == 4 && cells(map.about({2, 1}, 0)).size() == 1);
    CHECK(cells(map.about({kMost, kMost}, kMost)).size() == 12 && cells(map.about({-kMost, 0}, 5)).empty() && cells(map.about({1, 1}, -1)).empty());
    CHECK((Area{1, 2, 3, 4}.with({-1, 3, 3, 5}) == Area{-1, 2, 5, 6}) && (Area{1, 2, 3, 4}.with({2, 3, 1, 1}) == Area{1, 2, 3, 4}));

    // One that begins elsewhere: each cell of it has a number, row by row, and a value of its own.
    Cells<int> part(Area{-3, 7, 4, 3}, 5);
    CHECK(part.width() == 4 && part.height() == 3 && (part.area() == Area{-3, 7, 4, 3}) && part.all().size() == 12);
    CHECK(part.inside(-3, 7) && part.inside({0, 9}) && !part.inside(-4, 7) && !part.inside({1, 9}) && !part.inside(0, 10) && !part.inside(-3, 6));
    int next = 0;
    for (Point at : part.area()) {
        CHECK(part.index(at) == next && part.cell(next) == at && part.at(at) == 5);
        part.at(at) = next++;
    }
    CHECK(part.at(-2, 8) == 5 && part.all()[5] == 5 && part.all()[11] == 11);
    CHECK((part.part(-9, 8, 8, 1) == Area{-3, 8, 2, 1}) && (part.part({-1, 8, 9, 9}) == Area{-1, 8, 2, 2}) && (part.about({0, 7}, 1) == Area{-1, 7, 2, 2}));
    CHECK(part.fits(Cells<int>(Area{-3, 7, 4, 3})) && !part.fits(Cells<int>(4, 3)) && !part.fits(Cells<int>(Area{-3, 7, 3, 4})));
    Cells<int> other(5, 20, 1);
    other.fill(part, [](int value) { return value == 7 ? std::nullopt : std::optional(10 + value); });
    CHECK(other.at(0, 7) == 13 && other.at(0, 8) == 1 && other.at(0, 9) == 21 && other.at(1, 7) == 1);
}

// A map slides over a larger one: of every cell that it has it knows the last that was told of it
// since that came in, wherever it is.
TEST(Slides) {
    Rng rng(3);
    Cells<int> map(Area{-4, 2, 9, 7}, -1);
    std::map<std::pair<int, int>, int> told;
    for (Point at : map.area()) told[{at.x, at.y}] = -1;
    for (int i = 0; i < 400; i++) {
        const Point at{static_cast<int>(rng.between(-20, 20)), static_cast<int>(rng.between(-20, 20))};
        if (map.inside(at)) told[{at.x, at.y}] = map.at(at) = i;
        if (i % 5 == 0) {
            // (Now and then so far that it has nothing of what it had.)
            const Point first = i % 60 == 0 ? Point{-4, 2} : map.cell(0) + Point{static_cast<int>(rng.between(-3, 3)), static_cast<int>(rng.between(-3, 3))};
            map.slide(first, -2 - i);
            CHECK((map.area() == Area{first.x, first.y, 9, 7}));
            std::erase_if(told, [&](const auto &one) { return !map.inside(one.first.first, one.first.second); });
            for (Point cell : map.area()) told.try_emplace({cell.x, cell.y}, -2 - i);
        }
        CHECK(told.size() == 63 && std::ranges::all_of(told, [&](const auto &one) { return map.at(one.first.first, one.first.second) == one.second; }));
    }
}

// Noise runs softly over a plane without an end: at a corner of its grid it is 0, over an edge of
// that it goes on as it was, and everywhere it is the same again, but not for another seed.
TEST(Noise) {
    double most = 0, steepest = 0, sum = 0, squares = 0;
    int alike = 0, many = 0;
    constexpr double kStep = 1.0 / 16;
    for (Point at : Area{-160, -160, 320, 320}) {
        const double x = at.x * kStep, y = at.y * kStep;
        const double here = noise(7, x, y);
        CHECK(here == noise(7, x, y));
        if (at.x % 16 == 0 && at.y % 16 == 0) CHECK(here == 0);
        most = std::max(most, std::abs(here));
        steepest = std::max({steepest, std::abs(noise(7, x + kStep, y) - here), std::abs(noise(7, x, y + kStep) - here)});
        sum += here;
        squares += here * here;
        alike += here == noise(8, x, y) ? 1 : 0;
        many++;
    }
    CHECK(most > 0.5 && most <= 1 && steepest < 2.5 * kStep);
    CHECK(std::abs(sum / many) < 0.02 && std::abs(std::sqrt(squares / many) - 0.17) < 0.02);
    CHECK(alike == 400);  // (The corners alone.)
    // No square is as another one, in no direction, and far off it is as near by.
    for (Point other : {Point{1, 0}, Point{0, 1}, Point{1, 1}, Point{-1, 0}, Point{0, -1}, Point{1 << 20, 0}, Point{0, -(1 << 20)}}) {
        CHECK(std::abs(noise(7, 0.5, 0.5) - noise(7, 0.5 + other.x, 0.5 + other.y)) > 1e-3);
        CHECK(noise(7, 0.25 + other.x, 0.75 + other.y) != noise(7, 0.75 + other.y, 0.25 + other.x));
    }
    // On every system these are the numbers.
    CHECK(noise(7, 0.5, 0.25) == -0.037562438133818432 && noise(1ULL << 63, -1234567.875, 7654321.125) == 0.017535064050163592);
}

// Whether every open cell of a level is reached from its first room, by
// the four directions.
static bool inOnePiece(const Dungeon &level) {
    const Field &tiles = level.tiles;
    int open = 0;
    for (int y = 0; y < tiles.height(); y++) {
        for (int x = 0; x < tiles.width(); x++) open += tiles.at(x, y) != 0 ? 1 : 0;
    }
    Cells<int> reached(tiles.width(), tiles.height(), 0);
    const Dungeon::Room &first = level.rooms.at(0);
    std::vector<Point> found{{first.x + first.width / 2, first.y + first.height / 2}};
    reached.at(found[0]) = 1;
    for (std::size_t head = 0; head < found.size(); head++) {
        for (Point d : {Point{1, 0}, Point{-1, 0}, Point{0, 1}, Point{0, -1}}) {
            Point next{found[head].x + d.x, found[head].y + d.y};
            if (tiles.at(next.x, next.y) == 0 || reached.at(next) != 0) continue;
            reached.at(next) = 1;
            found.push_back(next);
        }
    }
    return static_cast<int>(found.size()) == open;
}

// Every dungeon is one piece, walled in, with rooms and no dead ends.
TEST(Dungeon) {
    for (int seed = 1; seed <= 20; seed++) {
        Rng rng(static_cast<std::uint64_t>(seed));
        int width = seed % 2 == 0 ? 60 : 59;
        int height = 31;
        Dungeon level = dungeon(width, height, rng, {});
        const Field &tiles = level.tiles;
        bool walled = true;
        for (int x = 0; x < width; x++) walled = walled && tiles.at(x, 0) == 0 && tiles.at(x, height - 1) == 0;
        for (int y = 0; y < height; y++) walled = walled && tiles.at(0, y) == 0 && tiles.at(width - 1, y) == 0;
        CHECK(walled);
        CHECK(level.rooms.size() >= 5);

        bool noDeadEnds = true;
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (tiles.at(x, y) == 0) continue;
                int exits = (tiles.at(x + 1, y) != 0) + (tiles.at(x - 1, y) != 0) + (tiles.at(x, y + 1) != 0) +
                            (tiles.at(x, y - 1) != 0);
                noDeadEnds = noDeadEnds && exits >= 2;
            }
        }
        CHECK(noDeadEnds);
        CHECK(inOnePiece(level));
    }
    // Rooms drawn by hand: a plan with a problem is told apart, and a
    // good one comes out as drawn, turned any way, in one piece with the
    // rest, its marks reported where they lie.
    DungeonPlan plan{{"..#..", "..T..", "..~..", ".....", "#...#"}, 1};
    CHECK(planProblem(plan, "#T").empty());
    CHECK(!planProblem({{"....", "....", "...."}, 1}, "#").empty());
    CHECK(!planProblem({{"...", ".#.", "..."}, 1}, "#").empty());
    CHECK(!planProblem({{".#.", "###", ".#."}, 1}, "#").empty());
    CHECK(!planProblem({{"#.#", "...", "###"}, 1}, "#").empty());
    CHECK(!planProblem({{"...", "..", "..."}, 1}, "#").empty());
    CHECK(planProblem({{".#...", ".#.#.", "...#."}, 1}, "#").empty());
    for (int seed = 1; seed <= 10; seed++) {
        Rng rng(static_cast<std::uint64_t>(seed));
        DungeonOptions options;
        options.plans = {plan};
        options.planned = 0.5;
        options.solid = "#T";
        options.loopLength = 10;
        Dungeon level = dungeon(61, 31, rng, options);
        CHECK(inOnePiece(level));
        int planned = 0;
        for (const Dungeon::Room &room : level.rooms) {
            if (room.shape != Dungeon::Shape::Plan) continue;
            planned++;
            CHECK(room.plan == 0 && room.width == 5 && room.height == 5 && room.marks.size() == 2);
            int floor = 0;
            for (int y = room.y; y < room.y + 5; y++) {
                for (int x = room.x; x < room.x + 5; x++) floor += level.tiles.at(x, y) == 1 ? 1 : 0;
            }
            CHECK(floor == 21);
            for (const Dungeon::Mark &mark : room.marks) {
                CHECK(mark.mark == 'T' || mark.mark == '~');
                CHECK(level.tiles.at(mark.x, mark.y) == (mark.mark == 'T' ? 0 : 1));
                // Both are on a middle line of the room.
                CHECK(mark.x == room.x + 2 || mark.y == room.y + 2);
            }
        }
        CHECK(planned > 0);
    }
    // Caves and plans side by side leave a cave with rock beyond every way
    // out of it now and then, where no door can lead on: a tunnel does, but
    // never through the rock of a plan.
    for (int seed = 1; seed <= 300; seed++) {
        Rng rng(static_cast<std::uint64_t>(seed));
        DungeonOptions options;
        options.caves = 1;
        options.plans = {{{"#T.##", "##.##", ".....", "##.#T", "##.##"}, 1}};
        options.planned = 0.5;
        options.solid = "#T";
        Dungeon level = dungeon(61, 31, rng, options);
        CHECK(inOnePiece(level));
        for (const Dungeon::Room &room : level.rooms) {
            for (const Dungeon::Mark &mark : room.marks) CHECK(level.tiles.at(mark.x, mark.y) == (mark.mark == 'T' ? 0 : 1));
        }
    }
    // The same seed, the same dungeon.
    Rng a(5);
    Rng b(5);
    Dungeon first = dungeon(41, 21, a, {});
    Dungeon second = dungeon(41, 21, b, {});
    bool same = first.rooms.size() == second.rooms.size();
    for (int y = 0; y < 21; y++) {
        for (int x = 0; x < 41; x++) same = same && first.tiles.at(x, y) == second.tiles.at(x, y);
    }
    CHECK(same);
}

// A map from rows of text: '#' is a wall, anything else floor. Gives the
// cost field (1 a floor, 0 a wall) and the opaque field (1 a wall).
static std::pair<Field, Field> map(const std::vector<std::string> &rows) {
    int width = static_cast<int>(rows[0].size());
    int height = static_cast<int>(rows.size());
    Field cost(width, height, 1);
    Field opaque(width, height, 0);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            if (rows[y][x] == '#') {
                cost.at(x, y) = 0;
                opaque.at(x, y) = 1;
            }
        }
    }
    return {cost, opaque};
}

TEST(Rl) {
    // The same seed, the same numbers; save and restore go on from there.
    Rng a(42);
    Rng b(42);
    bool same = true;
    for (int i = 0; i < 100; i++) same = same && a.next() == b.next();
    CHECK(same);
    std::string saved = a.save();
    std::uint32_t next = a.next();
    CHECK(b.restore(saved) && b.next() == next);
    CHECK(!b.restore("xyz") && !b.restore(std::string(32, 'g')) && !b.restore(saved.substr(0, 31) + "-") && !b.restore(saved.substr(0, 31) + "0"));
    CHECK(b.next() == a.next());  // What it does not take leaves it as it was.
    // An item of a list, by the same dice as a number between two.
    CHECK(a.below(7) == b.between(0, 6) && a.below(std::size_t{1} << 40) == static_cast<std::size_t>(b.between(0, (1LL << 40) - 1)) && a.below(1) == 0);
    int counts[6] = {};
    bool inRange = true;
    for (int i = 0; i < 6000; i++) {
        std::int64_t roll = a.between(1, 6);
        inRange = inRange && roll >= 1 && roll <= 6;
        if (roll >= 1 && roll <= 6) counts[roll - 1]++;
        double unit = a.unit();
        inRange = inRange && unit >= 0 && unit < 1;
    }
    CHECK(inRange);
    CHECK(*std::min_element(counts, counts + 6) > 850);

    // Field of view: a pillar casts a shadow, the walls are seen.
    auto [cost, opaque] = map({
        "#########",
        "#.......#",
        "#.......#",
        "#...#...#",
        "#.......#",
        "#.......#",
        "#########",
    });
    Field seen = fieldOfView(opaque, {4, 5}, 10);
    CHECK(seen.at(4, 5) == 1 && seen.at(4, 3) == 1 && seen.at(4, 2) == 0 && seen.at(4, 1) == 0);
    CHECK(seen.at(1, 1) == 1 && seen.at(0, 0) == 1 && seen.at(8, 6) == 1);
    // The radius is a circle.
    Field near = fieldOfView(opaque, {4, 5}, 2);
    CHECK(near.at(4, 3) == 1 && near.at(2, 4) == 1 && near.at(1, 1) == 0);

    // Light: full in the middle, fading, stopped by the pillar; two
    // lights add up.
    Lighting lit = lighting(opaque, {{{4, 5}, 3, Color::fromHex(0xff8000)}});
    CHECK(lit.red.at(4, 5) == 1 && lit.green.at(4, 5) > 0.5 && lit.green.at(4, 5) < 0.51 && lit.blue.at(4, 5) == 0);
    CHECK(lit.red.at(4, 4) < 1 && lit.red.at(4, 4) > lit.red.at(4, 2) && lit.red.at(1, 1) == 0);
    CHECK(lit.brightness.at(4, 4) == lit.red.at(4, 4));
    Lighting dim = lighting(opaque, {{{2, 3}, 1, kWhite}, {{2, 3}, 1, kWhite}}, Color::fromHex(0x202020));
    CHECK(dim.red.at(2, 3) > 2 && std::abs(dim.blue.at(7, 1) - 0x20 / 255.0) < 1e-9);
    // Some of the lights on top of the light of others is all of them at once.
    const std::vector<Light> stays{{{4, 5}, 3, Color::fromHex(0xff8000)}, {{7, 1}, 9, kWhite}};
    const std::vector<Light> moves{{{2, 3}, 4.5, Color::fromHex(0x3060ff)}, {{50, 50}, 3, kWhite}};
    std::vector<Light> every = stays;
    every.insert(every.end(), moves.begin(), moves.end());
    const Lighting once = lighting(opaque, every, Color::fromHex(0x202020));
    const Lighting twice = lighting(opaque, moves, lighting(opaque, stays, Color::fromHex(0x202020)));
    CHECK(std::ranges::equal(once.red.all(), twice.red.all()) && std::ranges::equal(once.green.all(), twice.green.all()));
    CHECK(std::ranges::equal(once.blue.all(), twice.blue.all()) && std::ranges::equal(once.brightness.all(), twice.brightness.all()));
    // In the dark, only as far as darkvision, and what is lit.
    Field dark = fieldOfView(opaque, {1, 1}, 10, lit.brightness, 0.5, 1.5);
    CHECK(dark.at(2, 2) == 1 && dark.at(6, 1) == 0 && dark.at(4, 5) == 1 && dark.at(7, 1) == 0);

    // On a random map: A sees B exactly when B sees A, and a wall is seen
    // exactly when the ground along it is, or the ground that it is the
    // corner of. So none has a hole in it.
    Rng rng(7);
    Field randomOpaque(24, 18, 0);
    for (int y = 0; y < 18; y++) {
        for (int x = 0; x < 24; x++) randomOpaque.at(x, y) = rng.unit() < 0.3 ? 1 : 0;
    }
    std::vector<Field> views;
    for (int y = 0; y < 18; y++) {
        for (int x = 0; x < 24; x++) views.push_back(fieldOfView(randomOpaque, {x, y}, 30));
    }
    auto wall = [&](int x, int y) { return randomOpaque.inside(x, y) && randomOpaque.at(x, y) != 0; };
    auto ground = [&](const Field &view, int x, int y) { return view.inside(x, y) && !wall(x, y) && view.at(x, y) != 0; };
    auto shown = [&](const Field &view, Point at) {
        for (int dx : {-1, 1}) {
            for (int dy : {-1, 1}) {
                if (ground(view, at.x + dx, at.y) || ground(view, at.x, at.y + dy)) return true;
                if (ground(view, at.x + dx, at.y + dy) && wall(at.x + dx, at.y) && wall(at.x, at.y + dy)) return true;
            }
        }
        return false;
    };
    bool symmetric = true;
    bool whole = true;
    for (int i = 0; i < 24 * 18; i++) {
        for (int j = 0; j < 24 * 18; j++) {
            Point a{i % 24, i / 24};
            Point b{j % 24, j / 24};
            if (randomOpaque.at(a) != 0) continue;
            if (randomOpaque.at(b) != 0) {
                whole = whole && (views[i].at(b) != 0) == shown(views[i], b);
            } else {
                symmetric = symmetric && views[i].at(b) == views[j].at(a);
            }
        }
    }
    CHECK(symmetric && whole);

    // Dijkstra: diagonal steps cost as much as straight ones, but (5, 5)
    // takes a step more, as the pillar's corner cannot be cut.
    Field distances = dijkstra(cost, {{{1, 1}, 0}});
    CHECK(distances.at(1, 1) == 0 && distances.at(4, 4) == 4 && distances.at(5, 5) == 5 && distances.at(7, 1) == 6);
    CHECK(std::isinf(distances.at(0, 0)) && std::isinf(distances.at(4, 3)));
    std::optional<Point> step = downhill(distances, {1, 5});
    CHECK(step && *step == (Point{1, 4}));
    CHECK(!downhill(distances, {1, 1}));

    // Of steps as low as one another: the one straight on, or else a straight
    // one. One that is not as low, or not next to it, is none.
    Field plain(7, 7, 1);
    Field corners = dijkstra(plain, {{{0, 0}, 0}, {{6, 6}, 0}});
    CHECK(downhill(corners, {3, 3}) == (Point{4, 4}) && downhill(corners, {3, 3}, {-1, -1}) == (Point{2, 2}));
    CHECK(downhill(corners, {3, 3}, {1, -1}) == (Point{4, 4}) && downhill(corners, {3, 3}, {-3, -3}) == (Point{4, 4}));
    Field side = dijkstra(plain, {{{6, 3}, 0}});
    CHECK(downhill(side, {3, 3}) == (Point{4, 3}) && downhill(side, {3, 3}, {1, 1}) == (Point{4, 4}) && downhill(side, {3, 3}, {}) == (Point{4, 3}));

    // No cutting corners: from (1,1) to (2,2) past a wall at (2,1).
    auto [corner, cornerOpaque] = map({
        "....",
        "..#.",
        "....",
    });
    (void)cornerOpaque;
    CHECK(path(corner, {1, 1}, {3, 0}).size() == 3);
    CHECK(path(corner, {1, 0}, {3, 1}).size() == 3);
    // A straight one takes no diagonal step where one could be taken.
    CHECK(path(corner, {0, 0}, {1, 2}).size() == 2);
    CHECK(path(corner, {0, 0}, {1, 2}, true).size() == 3);

    // A path goes around the pillar, as cheap as the Dijkstra map says.
    std::vector<Point> steps = path(cost, {4, 5}, {4, 1});
    CHECK(steps.size() == 4 && steps.back() == (Point{4, 1}));
    Field toTop = dijkstra(cost, {{{4, 1}, 0}});
    CHECK(toTop.at(4, 5) == 4);
    CHECK(path(cost, {4, 5}, {0, 0}).empty());
    CHECK(path(cost, {4, 5}, {4, 5}).empty());
    // Walled off: no path.
    auto [closed, closedOpaque] = map({
        ".#.",
        ".#.",
    });
    (void)closedOpaque;
    CHECK(path(closed, {0, 0}, {2, 1}).empty());

    // Start values from a field: the same as goals from a list.
    Field starts(cost.width(), cost.height(), std::numeric_limits<double>::infinity());
    starts.at(1, 1) = 0;
    Field fromField = dijkstra(cost, starts);
    bool sameMap = true;
    for (int y = 0; y < cost.height(); y++) {
        for (int x = 0; x < cost.width(); x++) {
            double a = fromField.at(x, y);
            double b = distances.at(x, y);
            sameMap = sameMap && (a == b || (std::isinf(a) && std::isinf(b)));
        }
    }
    CHECK(sameMap);

    // On any map, whatever its steps cost and wherever it starts, a cell is as
    // far as its own start says or the nearest cell beside it and a step more.
    bool nearest = true;
    for (int round = 0; round < 60; round++) {
        Field price(24, 18, 0);
        Field from(24, 18, std::numeric_limits<double>::infinity());
        // (From so far that a step more is no more.)
        double off = round % 10 == 4 ? 1e17 : -5;
        for (int y = 0; y < 18; y++) {
            for (int x = 0; x < 24; x++) {
                // One price for all, two far apart, or one for each.
                double dear = round % 3 == 0 ? 1 : round % 3 == 1 ? (rng.unit() < 0.1 ? 200 : 1)
                                                                  : rng.unit() + 0.1;
                if (rng.unit() < 0.7) price.at(x, y) = dear;
                if (rng.unit() < (round % 2 == 0 ? 0.01 : 0.9)) from.at(x, y) = std::floor(rng.unit() * 40) / 4 + off;
            }
        }
        Field far = dijkstra(price, from);
        for (Point at : price.area()) {
            double least = std::numeric_limits<double>::infinity();
            if (open(price, at)) {
                least = from.at(at);
                for (Point d : kNeighbours) {
                    if (!open(price, at + d) || !open(price, at + Point{d.x, 0}) || !open(price, at + Point{0, d.y})) continue;
                    least = std::min(least, far.at(at + d) + price.at(at));
                }
            }
            nearest = nearest && far.at(at) == least;
        }
    }
    CHECK(nearest);

    std::vector<Point> cells = line({0, 0}, {4, 2});
    CHECK(cells.size() == 5 && cells.front() == (Point{0, 0}) && cells.back() == (Point{4, 2}));
    CHECK(line({3, 3}, {3, 3}).size() == 1);
}

// Sight, light and ways are the same on a map that begins elsewhere, each on its own cells.
TEST(Elsewhere) {
    Rng rng(11);
    int ways = 0;
    for (int round = 0; round < 60; round++) {
        Field cost(19, 14, 0), opaque(19, 14, 0), from(19, 14, std::numeric_limits<double>::infinity());
        for (Point at : cost.area()) {
            if (rng.unit() < 0.75) cost.at(at) = rng.between(1, 3);
            if (rng.unit() < 0.2) opaque.at(at) = 1;
            if (rng.unit() < 0.05) from.at(at) = rng.between(-4, 9);
        }
        const auto far = [&] { return static_cast<int>(rng.between(-1, 1) * (1 << 23) + rng.between(-40, 40)); };
        const Point by{far(), far()};
        const auto on = [&](const Field &field) {
            Field all(Area{by.x, by.y, 19, 14});
            std::ranges::copy(field.all(), all.all().begin());
            return all;
        };
        const auto same = [&](const Field &here, const Field &there) { return (there.area() == Area{by.x, by.y, 19, 14}) && std::ranges::equal(here.all(), there.all()); };
        const auto back = [&](std::vector<Point> cells) {
            for (Point &cell : cells) cell = cell - by;
            return cells;
        };
        const auto some = [&] { return Point{static_cast<int>(rng.between(0, 18)), static_cast<int>(rng.between(0, 13))}; };
        const Point a = some(), b = some();
        const Field there = on(opaque);
        CHECK(same(fieldOfView(opaque, a, 9), fieldOfView(there, a + by, 9)));
        std::vector<Light> lights{{a, 4.5, Color::fromHex(0xff8000)}, {b, 7, Color::fromHex(0x3060ff)}};
        const Lighting lit = lighting(opaque, lights, Color::fromHex(0x202020));
        CHECK(same(fieldOfView(opaque, a, 9, lit.brightness, 0.4, 2), fieldOfView(there, a + by, 9, on(lit.brightness), 0.4, 2)));
        for (Light &light : lights) light.at = light.at + by;
        const Lighting shines = lighting(there, lights, Color::fromHex(0x202020));
        CHECK(same(lit.red, shines.red) && same(lit.green, shines.green) && same(lit.blue, shines.blue) && same(lit.brightness, shines.brightness));
        const Field open = on(cost), one = dijkstra(cost, {{a, 0}, {b, 3}});
        CHECK(same(one, dijkstra(open, {{a + by, 0}, {b + by, 3}})) && same(dijkstra(cost, from), dijkstra(open, on(from))) && same(chokes(cost), chokes(open)));
        const std::optional<Point> down = downhill(one, b), step = downhill(on(one), b + by);
        CHECK(down.has_value() == step.has_value() && (!down || *step == *down + by));
        const std::vector<Point> way = path(cost, a, b);
        CHECK(way == back(path(open, a + by, b + by)) && path(cost, a, b, true) == back(path(open, a + by, b + by, true)));
        ways += way.size() > 4 ? 1 : 0;
    }
    CHECK(ways > 20);
}
