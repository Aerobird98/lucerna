#include "dungeon.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

namespace lucerna {

namespace {

// The four directions a corridor runs in and a piece hangs together by.
constexpr Point kStraight[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};

// What a cave is grown in: rock (0) and open cells (1) that stay so, and
// cells where it grows.
constexpr int kGrows = 2;

// A quarter is laid of stones of about this many cells, and begins at one
// of so many.
constexpr int kStone = 200;
constexpr std::size_t kPicks = 8;

// A cave: noise, [fill] of it open, smoothed five times by a cellular
// automaton. 1 where it is open, 0 elsewhere.
Cells<int> grown(const Cells<int> &mould, double fill, Rng &rng) {
    Cells<int> open = mould;
    for (int &cell : open.all()) {
        if (cell == kGrows) cell = rng.unit() < fill ? 1 : 0;
    }
    for (int round = 0; round < 5; round++) {
        const Cells<int> before = open;
        for (int y = 0; y < mould.height(); y++) {
            for (int x = 0; x < mould.width(); x++) {
                if (mould.at(x, y) != kGrows) continue;
                int around = 0;
                for (Point d : kNeighbours) {
                    Point next{x + d.x, y + d.y};
                    if (before.inside(next)) around += before.at(next);
                }
                open.at(x, y) = around >= (before.at(x, y) != 0 ? 4 : 5) ? 1 : 0;
            }
        }
    }
    return open;
}

// The piece of cells marked [as] (1: open) that hangs together with
// [from], each now marked with [mark].
std::vector<Point> piece(Cells<int> &cells, Point from, int mark, int as = 1) {
    std::vector<Point> found{from};
    cells.at(from) = mark;
    for (std::size_t head = 0; head < found.size(); head++) {
        for (Point d : kStraight) {
            Point next{found[head].x + d.x, found[head].y + d.y};
            if (!cells.inside(next) || cells.at(next) != as) continue;
            cells.at(next) = mark;
            found.push_back(next);
        }
    }
    return found;
}

// Marks every piece with a number of its own, from 2 up; one of fewer
// than [least] cells is filled in (0). Gives the number of the largest,
// or 0 for none.
int numberPieces(Cells<int> &cells, std::size_t least) {
    int largest = 0;
    std::size_t most = 0;
    int mark = 2;
    for (int y = 0; y < cells.height(); y++) {
        for (int x = 0; x < cells.width(); x++) {
            if (cells.at(x, y) != 1) continue;
            std::vector<Point> found = piece(cells, {x, y}, mark);
            if (found.size() < least) {
                for (Point p : found) cells.at(p) = 0;
                continue;
            }
            if (found.size() > most) {
                most = found.size();
                largest = mark;
            }
            mark++;
        }
    }
    return largest;
}

// Joins every other piece to the main one by a tunnel: the shortest way
// through the rock from all that is joined so far to the nearest piece
// that is not, again and again. Rock marked below 0 is never dug.
void tunnel(Cells<int> &open, int main) {
    int w = open.width();
    int h = open.height();
    Cells<int> from(w, h, -1);  // Where the look came from, as y * w + x.
    for (;;) {
        from.fill(-1);
        std::vector<Point> cells;
        for (int y = 1; y < h - 1; y++) {
            for (int x = 1; x < w - 1; x++) {
                if (open.at(x, y) != main) continue;
                from.at(x, y) = y * w + x;
                cells.push_back({x, y});
            }
        }
        std::optional<Point> found;
        for (std::size_t head = 0; head < cells.size() && !found; head++) {
            Point at = cells[head];
            for (Point d : kStraight) {
                Point to{at.x + d.x, at.y + d.y};
                if (to.x < 1 || to.y < 1 || to.x >= w - 1 || to.y >= h - 1 || from.at(to) >= 0 || open.at(to) < 0) continue;
                from.at(to) = at.y * w + at.x;
                if (open.at(to) != 0) {
                    found = to;
                    break;
                }
                cells.push_back(to);
            }
        }
        if (!found) return;
        // The piece found becomes part of the main one, and so does the
        // way to it.
        piece(open, *found, main, open.at(*found));
        for (Point at = *found;;) {
            int back = from.at(at);
            at = {back % w, back / w};
            if (open.at(at) == main) break;
            open.at(at) = main;
        }
    }
}

// 1 where a cell has that mark, 0 elsewhere; a mark of 0 is no piece.
Field marked(const Cells<int> &cells, int mark) {
    Field out(cells.width(), cells.height(), 0);
    for (int y = 0; y < cells.height(); y++) {
        for (int x = 0; x < cells.width(); x++) out.at(x, y) = mark != 0 && cells.at(x, y) == mark ? 1 : 0;
    }
    return out;
}

// The open cells of a rectangle or a cave (a plan's are its rows).
// Whatever its shape, a room is open at its middle and reaches each side
// of its rectangle at an odd row or column, where a door can lead on (see
// Digger).
std::vector<Point> roomCells(const Dungeon::Room &room, Rng &rng) {
    int w = room.width;
    int h = room.height;
    Cells<int> open = room.shape == Dungeon::Shape::Cave ? grown(Cells<int>(w, h, kGrows), 0.55, rng) : Cells<int>(w, h, 1);
    // The odd column and row nearest the middle; the room's own corner is
    // on odd cells, so these are even offsets.
    Point middle{w / 2, h / 2};
    Point odd{middle.x & ~1, middle.y & ~1};
    // The middle, and a way from each side to it: thin passages into a
    // cave.
    open.at(middle) = 1;
    open.at(odd.x, middle.y) = 1;
    for (int y = 0; y < h; y++) open.at(odd.x, y) = 1;
    for (int x = 0; x < w; x++) open.at(x, odd.y) = 1;
    // Only what the middle reaches.
    std::vector<Point> cells = piece(open, middle, 2);
    for (Point &cell : cells) cell = {room.x + cell.x, room.y + cell.y};
    return cells;
}

// A plan's rows turned a quarter [way & 3] times and, from 4 up, mirrored.
std::vector<std::string> turned(const std::vector<std::string> &rows, int way) {
    std::vector<std::string> out = rows;
    if (way >= 4) {
        for (std::string &row : out) std::reverse(row.begin(), row.end());
    }
    for (int i = 0; i < (way & 3); i++) {
        std::size_t h = out.size();
        std::size_t w = out[0].size();
        std::vector<std::string> next(w, std::string(h, '#'));
        for (std::size_t y = 0; y < h; y++) {
            for (std::size_t x = 0; x < w; x++) next[x][h - 1 - y] = out[y][x];
        }
        out = std::move(next);
    }
    return out;
}

}  // namespace

std::string planProblem(const DungeonPlan &plan, const std::string &solid) {
    const std::vector<std::string> &rows = plan.rows;
    int h = static_cast<int>(rows.size());
    int w = h > 0 ? static_cast<int>(rows[0].size()) : 0;
    if (w < 3 || h < 3 || w > 63 || h > 63 || w % 2 == 0 || h % 2 == 0) {
        return "its width and height must be odd, from 3 to 63";
    }
    for (const std::string &row : rows) {
        if (static_cast<int>(row.size()) != w) return "its rows must be of one length";
        for (char c : row) {
            if (c < 32 || c > 126) return "it must be drawn with ASCII characters";
        }
    }
    if (!(plan.weight > 0)) return "its weight must be above 0";
    auto open = [&](int x, int y) { return solid.find(rows[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)]) == std::string::npos; };
    if (!open(w / 2, h / 2)) return "its middle must be floor";
    bool top = false, bottom = false, left = false, right = false;
    for (int x = 0; x < w; x += 2) {
        top = top || open(x, 0);
        bottom = bottom || open(x, h - 1);
    }
    for (int y = 0; y < h; y += 2) {
        left = left || open(0, y);
        right = right || open(w - 1, y);
    }
    if (!top || !bottom || !left || !right) {
        return "its floor must reach each side at an even row or column, counted from 0";
    }
    Cells<int> floor(w, h, 0);
    int cells = 0;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            floor.at(x, y) = open(x, y) ? 1 : 0;
            cells += floor.at(x, y);
        }
    }
    if (static_cast<int>(piece(floor, {w / 2, h / 2}, 2).size()) != cells) return "its floor must be of one piece";
    return "";
}

namespace {

// Digs a level of rooms and corridors, a stage after another: its
// quarters, rooms, caverns, mazes between them, doors that join it all,
// dead ends filled in, tunnels to what no door could join, loops.
class Digger {
   public:
    Digger(int width, int height, Rng &rng, const DungeonOptions &options)
        : rng_(rng),
          options_(options),
          width_(width),
          height_(height),
          right_((width - 2) % 2 == 1 ? width - 2 : width - 3),
          bottom_((height - 2) % 2 == 1 ? height - 2 : height - 3),
          out_{Field(width, height, Dungeon::kWall), Field(width, height, 0), {}},
          regions_(width, height, -1),
          quarters_(width, height, options.quarters.empty() ? -1 : 0),
          kept_(width, height, kFree) {
        for (const DungeonPlan &plan : options.plans) weights_.push_back(plan.weight);
    }

    Dungeon dig() {
        if (options_.quarters.size() > 1) divide();
        if (width_ >= 5 && height_ >= 5) {
            for (int i = 0; i < options_.roomTries; i++) room();
            caverns();
            mazes();
            join();
            fillDeadEnds();
            tunnels();
            if (options_.loopLength > 0) loops();
        }
        if (!options_.quarters.empty()) face();
        return std::move(out_);
    }

   private:
    // What a cell is kept for: no corridor runs where a room's rectangle or
    // the ground of a cavern is, open or not; some of a room are never
    // filled in as a dead end, the rock of a plan never becomes a door, and
    // that of a cavern only gives way to one beside it.
    enum Kept { kFree,
                kRoom,
                kLasting,
                kRock,
                kCavern };

    // A room to be: its size, and the plan it is of (-1: none), with the
    // rows of that as they are turned.
    struct Draft {
        int width = 0;
        int height = 0;
        int plan = -1;
        std::vector<std::string> rows;
    };

    // Rock between two or more regions, where a door would join them.
    struct Connector {
        Point at;
        std::vector<int> regions;
    };

    // What a quarter has of its own, or the level's.
    template <typename T>
    static T ownOr(T own, T level) {
        return own >= 0 ? own : level;
    }

    bool isOpen(Point p) const { return out_.tiles.at(p) != Dungeon::kWall; }

    void newRegion() { regionCount_++; }
    void carve(Point p) {
        out_.tiles.at(p) = Dungeon::kFloor;
        regions_.at(p) = regionCount_ - 1;
    }
    void door(Point p) { out_.tiles.at(p) = Dungeon::kDoor; }
    bool doorNear(Point p) const {
        for (Point d : kStraight) {
            if (out_.tiles.inside(p.x + d.x, p.y + d.y) && out_.tiles.at(p.x + d.x, p.y + d.y) == Dungeon::kDoor) return true;
        }
        return false;
    }

    // A cell of the level, one as likely as another. (Braces throw the dice in
    // order. The arguments of a call come in any, by the compiler.)
    Point anywhere() { return {static_cast<int>(rng_.between(0, width_ - 1)), static_cast<int>(rng_.between(0, height_ - 1))}; }

    // Cuts the level into its quarters. The ground is taken as stones, each
    // all that is nearest to one of some cells strewn over it. A quarter
    // grows from a stone of its own, stone by stone wherever it can, and
    // next is always the one that is the smallest for its share: so they
    // meet anywhere, in borders that wind.
    void divide() {
        struct Part {
            double share;             // How big it is to be, 1 to 2.
            std::vector<Point> edge;  // Where it can grow.
            std::size_t size = 0;
        };
        std::vector<Part> parts;
        std::size_t many = std::max(options_.quarters.size() * kPicks, static_cast<std::size_t>(width_ * height_ / kStone));
        std::vector<Point> middles;
        while (middles.size() < many) middles.push_back(anywhere());
        std::vector<std::vector<Point>> stones(many);
        Cells<int> stoneAt(width_, height_, 0);
        for (int y = 0; y < height_; y++) {
            for (int x = 0; x < width_; x++) {
                auto far = [&](Point middle) { return (middle.x - x) * (middle.x - x) + (middle.y - y) * (middle.y - y); };
                auto nearest = std::min_element(middles.begin(), middles.end(), [&](Point a, Point b) { return far(a) < far(b); }) - middles.begin();
                stoneAt.at(x, y) = static_cast<int>(nearest);
                stones[static_cast<std::size_t>(nearest)].push_back({x, y});
            }
        }
        quarters_.fill(-1);
        auto take = [&](std::size_t index, Point from) {
            const std::vector<Point> &stone = stones[static_cast<std::size_t>(stoneAt.at(from))];
            parts[index].size += stone.size();
            for (Point at : stone) quarters_.at(at) = static_cast<int>(index);
            for (Point at : stone) {
                for (Point d : kStraight) {
                    Point to{at.x + d.x, at.y + d.y};
                    if (quarters_.inside(to) && quarters_.at(to) < 0) parts[index].edge.push_back(to);
                }
            }
        };
        std::vector<Point> seeds;
        for (std::size_t i = 0; i < options_.quarters.size(); i++) {
            auto from = middles.begin() + static_cast<std::ptrdiff_t>(i * kPicks);
            seeds.push_back(farthest(from, from + kPicks, seeds));
            parts.push_back({1 + rng_.unit(), {}});
        }
        for (std::size_t i = 0; i < seeds.size(); i++) take(i, seeds[i]);
        for (;;) {
            Part *next = nullptr;
            for (Part &part : parts) {
                if (!part.edge.empty() && (next == nullptr || static_cast<double>(part.size) / part.share < static_cast<double>(next->size) / next->share)) next = &part;
            }
            if (next == nullptr) break;
            std::swap(next->edge[static_cast<std::size_t>(rng_.between(0, static_cast<std::int64_t>(next->edge.size()) - 1))], next->edge.back());
            Point at = next->edge.back();
            next->edge.pop_back();
            if (quarters_.at(at) < 0) take(static_cast<std::size_t>(next - parts.data()), at);
        }
    }
    // Of a few cells the one farthest from some others, for the width and
    // the height of the level.
    Point farthest(std::vector<Point>::const_iterator from, std::vector<Point>::const_iterator to, const std::vector<Point> &others) const {
        auto away = [&](Point at) {
            double nearest = 2;
            for (Point other : others) {
                nearest = std::min(nearest, std::hypot((at.x - other.x) / static_cast<double>(width_), (at.y - other.y) / static_cast<double>(height_)));
            }
            return nearest;
        };
        return *std::max_element(from, to, [&](Point a, Point b) { return away(a) < away(b); });
    }

    // The quarter of a number, or for -1 one that has all as the level.
    const DungeonQuarter &quarterOf(int index) const {
        static const DungeonQuarter kAnywhere;
        return index >= 0 ? options_.quarters[static_cast<std::size_t>(index)] : kAnywhere;
    }
    const std::optional<DungeonCavern> &cavernOf(int index) const {
        const DungeonQuarter &quarter = quarterOf(index);
        return quarter.cavern ? quarter.cavern : options_.cavern;
    }

    // A plan for a room, by the weights of those that fit the quarter; -1
    // for none. (No die is thrown where none could come of it.)
    int pickPlan(int index) {
        const DungeonQuarter &quarter = quarterOf(index);
        auto weightOf = [&](std::size_t i) {
            const std::string &group = options_.plans[i].group;
            bool fits = group == quarter.group || (!cavernOf(index) && (quarter.group.empty() || group.empty()));
            return fits ? weights_[i] : 0;
        };
        double fitting = 0;
        for (std::size_t i = 0; i < weights_.size(); i++) fitting += weightOf(i);
        double planned = ownOr(quarter.planned, options_.planned);
        if (fitting <= 0 || planned <= 0 || rng_.unit() >= planned) return -1;
        double pick = rng_.unit() * fitting;
        int last = -1;
        for (std::size_t i = 0; i < weights_.size() && pick >= 0; i++) {
            if (weightOf(i) <= 0) continue;
            last = static_cast<int>(i);
            pick -= weightOf(i);
        }
        return last;
    }

    Draft draft(int index) {
        Draft made;
        made.plan = pickPlan(index);
        if (made.plan >= 0) {
            made.rows = turned(options_.plans[static_cast<std::size_t>(made.plan)].rows, static_cast<int>(rng_.between(0, 7)));
            made.width = static_cast<int>(made.rows[0].size());
            made.height = static_cast<int>(made.rows.size());
        } else if (!cavernOf(index)) {
            int most = std::max(ownOr(quarterOf(index).roomSize, options_.roomSize), 0);
            int size = static_cast<int>(rng_.between(1, 1 + most)) * 2 + 1;
            int stretch = static_cast<int>(rng_.between(0, 1 + size / 2)) * 2;
            bool wide = rng_.between(0, 1) == 0;
            made.width = size + (wide ? stretch : 0);
            made.height = size + (wide ? 0 : stretch);
        }
        return made;
    }

    // An odd number from [low] to [high]: rooms lie at odd places.
    int oddBetween(int low, int high) { return low + static_cast<int>(rng_.between(0, (high - low) / 2)) * 2; }

    // Whether a rectangle is a cell away from every room.
    bool isApart(int x, int y, int width, int height) const {
        return std::none_of(out_.rooms.begin(), out_.rooms.end(), [&](const Dungeon::Room &other) {
            return x <= other.x + other.width && other.x <= x + width && y <= other.y + other.height && other.y <= y + height;
        });
    }

    // Whether a room may lie where it is: its middle in its quarter, and in
    // a cavern its corners too, for it is to be a part of that.
    bool isAtHome(const Dungeon::Room &room) const {
        int right = room.x + room.width - 1;
        int bottom = room.y + room.height - 1;
        auto isOwn = [&](int x, int y) { return quarters_.at(x, y) == room.quarter; };
        return isOwn(room.x + room.width / 2, room.y + room.height / 2) &&
               (!cavernOf(room.quarter) || (isOwn(room.x, room.y) && isOwn(right, room.y) && isOwn(room.x, bottom) && isOwn(right, bottom)));
    }

    // Tries one room: of an odd size at an odd place, touching no other. Its
    // quarter is that of a cell picked at random; what it takes of the next
    // one is of its own from then on. In a cavern there are only rooms drawn
    // by hand.
    void room() {
        int index = options_.quarters.empty() ? -1 : quarters_.at(anywhere());
        Draft made = draft(index);
        int farX = right_ - made.width + 1;
        int farY = bottom_ - made.height + 1;
        if (made.width == 0 || farX < 1 || farY < 1) return;
        Dungeon::Room room{0, 0, made.width, made.height, Dungeon::Shape::Rectangle, made.plan, index, {}};
        bool found = false;
        for (int i = 0; i < 10 && !found; i++) {
            room.x = oddBetween(1, farX);
            room.y = oddBetween(1, farY);
            found = isAtHome(room);
        }
        if (!found || !isApart(room.x, room.y, room.width, room.height)) return;
        double caves = ownOr(quarterOf(index).caves, options_.caves);
        newRegion();
        for (int dy = 0; dy < room.height; dy++) {
            for (int dx = 0; dx < room.width; dx++) quarters_.at(room.x + dx, room.y + dy) = index;
        }
        if (made.plan >= 0) {
            room.shape = Dungeon::Shape::Plan;
            digPlan(room, made.rows);
            weights_[static_cast<std::size_t>(made.plan)] /= 2;  // (So that others come too.)
        } else {
            if (caves > 0 && room.width >= 5 && room.height >= 5 && rng_.unit() < caves) room.shape = Dungeon::Shape::Cave;
            for (int dy = 0; dy < room.height; dy++) {
                for (int dx = 0; dx < room.width; dx++) kept_.at(room.x + dx, room.y + dy) = kRoom;
            }
            for (Point p : roomCells(room, rng_)) carve(p);
        }
        out_.rooms.push_back(std::move(room));
    }

    void digPlan(Dungeon::Room &room, const std::vector<std::string> &rows) {
        for (int dy = 0; dy < room.height; dy++) {
            for (int dx = 0; dx < room.width; dx++) {
                Point p{room.x + dx, room.y + dy};
                char c = rows[static_cast<std::size_t>(dy)][static_cast<std::size_t>(dx)];
                bool rock = options_.solid.find(c) != std::string::npos;
                if (c != '.' && c != '#') room.marks.push_back({p.x, p.y, c});
                kept_.at(p) = rock ? kRock : kLasting;
                if (!rock) carve(p);
            }
        }
    }

    // One cave all over the level, or over each quarter that is to be one.
    void caverns() {
        if (options_.quarters.empty()) cavern(-1);
        for (std::size_t i = 0; i < options_.quarters.size(); i++) cavern(static_cast<int>(i));
    }

    // It grows in its quarter alone, with rock all round it, that ways on
    // from there are dug through (see tunnels and loops); and on to the
    // rooms drawn by hand that are there already.
    void cavern(int index) {
        const std::optional<DungeonCavern> &options = cavernOf(index);
        if (!options) return;
        Cells<int> mould(width_, height_, 0);
        for (int y = 1; y <= bottom_; y++) {
            for (int x = 1; x <= right_; x++) {
                Point at{x, y};
                if (quarters_.at(at) != index) continue;
                if (kept_.at(at) != kFree) {
                    mould.at(at) = isOpen(at) ? 1 : 0;
                } else {
                    kept_.at(at) = kCavern;
                    if (isInner(at)) mould.at(at) = kGrows;
                }
            }
        }
        Cells<int> open = grown(mould, options->open, rng_);
        int main = numberPieces(open, 12);
        if (main == 0) return;
        open.fill(mould, [](int cell) { return cell == 0 ? std::optional(-1) : std::nullopt; });
        tunnel(open, main);
        newRegion();
        for (int y = 1; y <= bottom_; y++) {
            for (int x = 1; x <= right_; x++) {
                if (open.at(x, y) == main) carve({x, y});
            }
        }
        chambers(index, *options);
    }

    // Whether no cell around one is of another quarter.
    bool isInner(Point at) const {
        return std::all_of(std::begin(kNeighbours), std::end(kNeighbours), [&](Point d) { return quarters_.at(at.x + d.x, at.y + d.y) == quarters_.at(at); });
    }

    // The largest squares of a cavern first, then smaller ones.
    void chambers(int index, const DungeonCavern &options) {
        for (int side = std::max(options.least, options.chamber); side >= options.least; side -= 2) {
            for (int y = 1; y + side <= bottom_ + 1; y++) {
                for (int x = 1; x + side <= right_ + 1; x++) {
                    if (quarters_.at(x, y) == index && isApart(x, y, side, side) && isWide(x, y, side)) {
                        out_.rooms.push_back({x, y, side, side, Dungeon::Shape::Cave, -1, index, {}});
                    }
                }
            }
        }
    }
    bool isWide(int x, int y, int side) const {
        for (int dy = 0; dy < side; dy++) {
            for (int dx = 0; dx < side; dx++) {
                if (!isOpen({x + dx, y + dy})) return false;
            }
        }
        return true;
    }

    // A winding corridor grown into every stretch of rock left.
    void mazes() {
        for (int y = 1; y <= bottom_; y += 2) {
            for (int x = 1; x <= right_; x += 2) {
                if (!isOpen({x, y}) && kept_.at(x, y) == kFree) maze({x, y});
            }
        }
    }

    // Corridors that wind from a cell on, wherever there is rock left of its
    // quarter.
    void maze(Point start) {
        auto canCarve = [&](Point p, Point d) {
            Point to{p.x + d.x * 2, p.y + d.y * 2};
            return to.x >= 1 && to.y >= 1 && to.x <= right_ && to.y <= bottom_ && !isOpen(to) && kept_.at(to) == kFree && quarters_.at(to) == quarters_.at(start);
        };
        double winding = ownOr(quarterOf(quarters_.at(start)).winding, options_.winding);
        newRegion();
        carve(start);
        std::vector<Point> cells{start};
        int last = -1;
        while (!cells.empty()) {
            Point cell = cells.back();
            std::vector<int> ways;
            for (int d = 0; d < 4; d++) {
                if (canCarve(cell, kStraight[d])) ways.push_back(d);
            }
            if (ways.empty()) {
                cells.pop_back();
                last = -1;
                continue;
            }
            bool on = last >= 0 && std::find(ways.begin(), ways.end(), last) != ways.end() && rng_.unit() >= winding;
            if (!on) last = ways[static_cast<std::size_t>(rng_.between(0, static_cast<std::int64_t>(ways.size()) - 1))];
            Point d = kStraight[last];
            carve({cell.x + d.x, cell.y + d.y});
            quarters_.at(cell.x + d.x, cell.y + d.y) = quarters_.at(start);
            carve({cell.x + d.x * 2, cell.y + d.y * 2});
            cells.push_back({cell.x + d.x * 2, cell.y + d.y * 2});
        }
    }

    std::vector<Connector> connectors() const {
        std::vector<Connector> found;
        for (int y = 1; y < height_ - 1; y++) {
            for (int x = 1; x < width_ - 1; x++) {
                if (isOpen({x, y})) continue;
                std::vector<int> touching;
                for (Point d : kStraight) {
                    int region = regions_.at(x + d.x, y + d.y);
                    if (region >= 0) addNew(touching, region);
                }
                if (touching.size() >= 2) found.push_back({{x, y}, std::move(touching)});
            }
        }
        return found;
    }

    static void addNew(std::vector<int> &list, int value) {
        if (std::find(list.begin(), list.end(), value) == list.end()) list.push_back(value);
    }

    // Joins every region into one: opens a connector at random, merges
    // what it joins, drops the connectors that now join nothing new, but
    // keeps a few of them as extra doors.
    void join() {
        // What each region has become a part of.
        std::vector<int> merged(static_cast<std::size_t>(regionCount_));
        for (int i = 0; i < regionCount_; i++) merged[static_cast<std::size_t>(i)] = i;
        auto joinedBy = [&](const Connector &connector) {
            std::vector<int> joined;
            for (int region : connector.regions) addNew(joined, merged[static_cast<std::size_t>(region)]);
            return joined;
        };
        std::vector<Connector> left = connectors();
        int apart = regionCount_;
        while (apart > 1 && !left.empty()) {
            auto pick = static_cast<std::size_t>(rng_.between(0, static_cast<std::int64_t>(left.size()) - 1));
            Point opened = left[pick].at;
            std::vector<int> joined = joinedBy(left[pick]);
            door(opened);
            for (int &region : merged) {
                if (std::find(joined.begin(), joined.end(), region) != joined.end()) region = joined.front();
            }
            apart -= static_cast<int>(joined.size()) - 1;
            std::vector<Connector> still;
            for (Connector &other : left) {
                if (other.at == opened) continue;
                if (joinedBy(other).size() > 1) {
                    still.push_back(std::move(other));
                } else if (options_.loopLength <= 0 && !doorNear(other.at) && rng_.unit() < options_.extraDoors) {
                    door(other.at);
                }
            }
            left = std::move(still);
        }
    }

    // Fills in the dead ends, until every corridor leads somewhere; the
    // same trims the nooks of a cave, but never its middle, and nothing
    // of a plan.
    void fillDeadEnds() {
        for (const Dungeon::Room &room : out_.rooms) kept_.at(room.x + room.width / 2, room.y + room.height / 2) = kLasting;
        for (bool changed = true; changed;) {
            changed = false;
            for (int y = 1; y < height_ - 1; y++) {
                for (int x = 1; x < width_ - 1; x++) {
                    if (!isOpen({x, y}) || kept_.at(x, y) == kLasting) continue;
                    int exits = 0;
                    for (Point d : kStraight) exits += isOpen({x + d.x, y + d.y}) ? 1 : 0;
                    if (exits > 1) continue;
                    out_.tiles.at(x, y) = Dungeon::kWall;
                    changed = true;
                }
            }
        }
    }

    // Leads a tunnel to every room that no door could join to the rest: a
    // cave now and then meets nothing but the rock of other rooms, on
    // every side.
    void tunnels() {
        Cells<int> open(width_, height_, 0);
        for (int y = 0; y < height_; y++) {
            for (int x = 0; x < width_; x++) {
                if (isOpen({x, y})) {
                    open.at(x, y) = 1;
                } else if (kept_.at(x, y) == kRock) {
                    open.at(x, y) = -1;
                }
            }
        }
        int main = numberPieces(open, 1);
        if (main == 0) return;
        tunnel(open, main);
        for (int y = 0; y < height_; y++) {
            for (int x = 0; x < width_; x++) {
                if (open.at(x, y) == main && !isOpen({x, y})) carve({x, y});
            }
        }
    }

    // Loops by measure: a wall with open cells on two opposite sides and
    // rock on the other two becomes a door if the way round is longer than
    // loopLength. Where a cavern begins beside it, its open cells may lie a
    // little further in: the door leads through the rock to them.
    void loops() {
        std::vector<Point> walls;
        for (int y = 1; y < height_ - 1; y++) {
            for (int x = 1; x < width_ - 1; x++) {
                if (!isOpen({x, y})) walls.push_back({x, y});
            }
        }
        for (std::size_t i = walls.size(); i > 1; i--) {
            std::swap(walls[i - 1], walls[static_cast<std::size_t>(rng_.between(0, static_cast<std::int64_t>(i) - 1))]);
        }
        Cells<int> steps(width_, height_, -1);
        for (Point wall : walls) {
            if (doorNear(wall) || kept_.at(wall) == kRock || kept_.at(wall) == kCavern) continue;
            for (int i = 0; i < 2; i++) {
                Point way = kStraight[i], back{-way.x, -way.y}, side = kStraight[1 - i];
                if (isOpen({wall.x + side.x, wall.y + side.y}) || isOpen({wall.x - side.x, wall.y - side.y})) continue;
                Point from = through(wall, way);
                Point to = through(wall, back);
                if (!isOpen(from) || !isOpen(to) || isNear(from, to, steps)) continue;
                lead(wall, way);
                lead(wall, back);
                door(wall);
                break;
            }
        }
    }

    // The next cell in a direction, or, if that is the rock of a cavern and
    // not too thick, the open one behind it.
    Point through(Point at, Point way) const {
        for (int i = 0; i < 6; i++) {
            at = {at.x + way.x, at.y + way.y};
            if (kept_.at(at) != kCavern || isOpen(at)) break;
        }
        return at;
    }
    // Digs from a wall on to the next open cell in a direction.
    void lead(Point wall, Point way) {
        for (Point at{wall.x + way.x, wall.y + way.y}; !isOpen(at); at = {at.x + way.x, at.y + way.y}) carve(at);
    }

    // Whether one open cell is within loopLength steps of another along
    // the four directions. [steps] is room to work in.
    bool isNear(Point from, Point to, Cells<int> &steps) const {
        steps.fill(-1);
        steps.at(from) = 0;
        std::vector<Point> frontier{from};
        for (std::size_t head = 0; head < frontier.size(); head++) {
            Point at = frontier[head];
            int taken = steps.at(at);
            if (taken >= options_.loopLength) return false;
            for (Point d : kStraight) {
                Point next{at.x + d.x, at.y + d.y};
                if (!isOpen(next) || steps.at(next) >= 0) continue;
                if (next == to) return true;
                steps.at(next) = taken + 1;
                frontier.push_back(next);
            }
        }
        return false;
    }

    // Rock and doors go to the quarter of the floor beside them, the first
    // of them where there is more than one, so that a wall between two is
    // all of one.
    void face() {
        for (int y = 0; y < height_; y++) {
            for (int x = 0; x < width_; x++) {
                int quarter = quarters_.at(x, y);
                if (out_.tiles.at(x, y) != Dungeon::kFloor) {
                    int first = static_cast<int>(options_.quarters.size());
                    for (Point d : kNeighbours) {
                        Point by{x + d.x, y + d.y};
                        if (out_.tiles.inside(by) && out_.tiles.at(by) == Dungeon::kFloor) first = std::min(first, quarters_.at(by));
                    }
                    if (first < static_cast<int>(options_.quarters.size())) quarter = first;
                }
                out_.quarters.at(x, y) = quarter;
            }
        }
    }

    Rng &rng_;
    const DungeonOptions &options_;
    int width_;
    int height_;
    int right_;  // The last odd column and row that can be open.
    int bottom_;
    Dungeon out_;
    Cells<int> regions_;  // The region of every open cell, -1 for rock.
    int regionCount_ = 0;
    Cells<int> quarters_;          // The quarter of every cell, -1 for none.
    Cells<int> kept_;              // See Kept.
    std::vector<double> weights_;  // Of the plans, as they are now.
};

}  // namespace

Dungeon dungeon(int width, int height, Rng &rng, const DungeonOptions &options) {
    return Digger(width, height, rng, options).dig();
}

Field blob(int width, int height, Rng &rng) {
    Cells<int> mould(width, height, 0);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            // How far off the middle, of the way to the edge.
            double across = (2 * x + 1 - width) / (width - 1.0);
            double down = (2 * y + 1 - height) / (height - 1.0);
            if (across * across + down * down < 1) mould.at(x, y) = kGrows;
        }
    }
    Cells<int> open = grown(mould, 0.55, rng);
    return marked(open, numberPieces(open, 1));
}

}  // namespace lucerna
