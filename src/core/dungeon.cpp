#include "dungeon.hpp"

#include <algorithm>
#include <optional>

namespace lucerna {

namespace {

// The four directions a corridor runs in and a piece hangs together by.
constexpr Point kStraight[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};

// Brogue's cave: noise, of which [fill] is open (1), smoothed five times
// by a cellular automaton. It keeps [edge] cells off the sides.
Cells<int> caveNoise(int width, int height, int edge, double fill, Rng &rng) {
    Cells<int> open(width, height, 0);
    for (int y = edge; y < height - edge; y++) {
        for (int x = edge; x < width - edge; x++) open.at(x, y) = rng.unit() < fill ? 1 : 0;
    }
    for (int round = 0; round < 5; round++) {
        const Cells<int> before = open;
        for (int y = edge; y < height - edge; y++) {
            for (int x = edge; x < width - edge; x++) {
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
    Cells<int> open = room.shape == Dungeon::Shape::Cave ? caveNoise(w, h, 0, 0.55, rng) : Cells<int>(w, h, 1);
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

// Digs a level of rooms and corridors, a stage after another: rooms,
// caverns, mazes between them, doors that join it all, dead ends filled in,
// tunnels to what no door could join, loops.
class Digger {
   public:
    Digger(int width, int height, Rng &rng, const DungeonOptions &options)
        : rng_(rng),
          options_(options),
          width_(width),
          height_(height),
          right_((width - 2) % 2 == 1 ? width - 2 : width - 3),
          bottom_((height - 2) % 2 == 1 ? height - 2 : height - 3),
          out_{Field(width, height, Dungeon::kWall), {}},
          regions_(width, height, -1),
          kept_(width, height, kFree) {
        for (const DungeonQuarter &quarter : options.quarters) areas_ += areaOf(quarter);
    }

    Dungeon dig() {
        if (width_ >= 5 && height_ >= 5) {
            for (int i = 0; i < options_.roomTries; i++) room();
            caverns();
            mazes();
            join();
            fillDeadEnds();
            tunnels();
            if (options_.loopLength > 0) loops();
        }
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

    static long long areaOf(const DungeonQuarter &quarter) {
        return static_cast<long long>(std::max(quarter.width, 0)) * std::max(quarter.height, 0);
    }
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

    // Which quarter the next room is tried in, each as likely as it is
    // large; -1 with none.
    int pickQuarter() {
        if (areas_ <= 0) return -1;
        long long pick = rng_.between(0, areas_ - 1);
        int last = static_cast<int>(options_.quarters.size()) - 1;
        for (int i = 0; i < last; i++) {
            pick -= areaOf(options_.quarters[static_cast<std::size_t>(i)]);
            if (pick < 0) return i;
        }
        return last;
    }

    // A plan for a room, by the weights of those that fit the quarter; -1
    // for none. (No die is thrown where none could come of it.)
    int pickPlan(const DungeonQuarter &quarter) {
        auto fits = [&](const DungeonPlan &plan) {
            return quarter.group.empty() || plan.group.empty() || plan.group == quarter.group;
        };
        double fitting = 0;
        for (const DungeonPlan &plan : options_.plans) fitting += fits(plan) ? plan.weight : 0;
        double planned = ownOr(quarter.planned, options_.planned);
        if (fitting <= 0 || planned <= 0 || rng_.unit() >= planned) return -1;
        double pick = rng_.unit() * fitting;
        int last = -1;
        for (std::size_t i = 0; i < options_.plans.size() && pick >= 0; i++) {
            if (!fits(options_.plans[i])) continue;
            last = static_cast<int>(i);
            pick -= options_.plans[i].weight;
        }
        return last;
    }

    Draft draft(const DungeonQuarter &quarter) {
        Draft made;
        made.plan = pickPlan(quarter);
        if (made.plan >= 0) {
            made.rows = turned(options_.plans[static_cast<std::size_t>(made.plan)].rows, static_cast<int>(rng_.between(0, 7)));
            made.width = static_cast<int>(made.rows[0].size());
            made.height = static_cast<int>(made.rows.size());
            return made;
        }
        int most = std::max(ownOr(quarter.roomSize, options_.roomSize), 0);
        int size = static_cast<int>(rng_.between(1, 1 + most)) * 2 + 1;
        int stretch = static_cast<int>(rng_.between(0, 1 + size / 2)) * 2;
        bool wide = rng_.between(0, 1) == 0;
        made.width = size + (wide ? stretch : 0);
        made.height = size + (wide ? 0 : stretch);
        return made;
    }

    // An odd number from [low] to [high]: rooms lie at odd places.
    int oddBetween(int low, int high) { return low + static_cast<int>(rng_.between(0, (high - low) / 2)) * 2; }

    // The quarter of a number, or for -1 one that has all as the level.
    const DungeonQuarter &quarterAt(int index) const {
        static const DungeonQuarter kAnywhere;
        return index >= 0 ? options_.quarters[static_cast<std::size_t>(index)] : kAnywhere;
    }
    // What can be open of it, or of the level: from one odd column and row
    // to another.
    struct Ground {
        int left, top, right, bottom;
    };
    Ground groundOf(int index) const {
        if (index < 0) return {1, 1, right_, bottom_};
        const DungeonQuarter &quarter = quarterAt(index);
        return {std::max(1, quarter.x) | 1, std::max(1, quarter.y) | 1, (std::min(right_, quarter.x + quarter.width - 1) - 1) | 1,
                (std::min(bottom_, quarter.y + quarter.height - 1) - 1) | 1};
    }
    const std::optional<DungeonCavern> &cavernOf(int index) const {
        const DungeonQuarter &quarter = quarterAt(index);
        return quarter.cavern ? quarter.cavern : options_.cavern;
    }

    // Whether a rectangle is a cell away from every room.
    bool isApart(int x, int y, int width, int height) const {
        return std::none_of(out_.rooms.begin(), out_.rooms.end(), [&](const Dungeon::Room &other) {
            return x <= other.x + other.width && other.x <= x + width && y <= other.y + other.height && other.y <= y + height;
        });
    }

    // Tries one room: of an odd size at an odd place, touching no other,
    // and none in a cavern.
    void room() {
        int index = pickQuarter();
        if (cavernOf(index)) return;
        const DungeonQuarter &quarter = quarterAt(index);
        Draft made = draft(quarter);
        if (made.width > right_ || made.height > bottom_) return;
        Ground ground = groundOf(index);
        int farX = ground.right - made.width + 1;
        int farY = ground.bottom - made.height + 1;
        if (farX < ground.left || farY < ground.top) return;
        int x = oddBetween(ground.left, farX);
        int y = oddBetween(ground.top, farY);
        if (!isApart(x, y, made.width, made.height)) return;
        Dungeon::Room room{x, y, made.width, made.height, Dungeon::Shape::Rectangle, made.plan, index, {}};
        double caves = ownOr(quarter.caves, options_.caves);
        newRegion();
        if (made.plan >= 0) {
            room.shape = Dungeon::Shape::Plan;
            digPlan(room, made.rows);
        } else {
            if (caves > 0 && room.width >= 5 && room.height >= 5 && rng_.unit() < caves) room.shape = Dungeon::Shape::Cave;
            for (int dy = 0; dy < room.height; dy++) {
                for (int dx = 0; dx < room.width; dx++) kept_.at(x + dx, y + dy) = kRoom;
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

    // It is grown in its quarter alone, with rock all round it, that ways
    // on from there are dug through (see tunnels and loops).
    void cavern(int index) {
        const std::optional<DungeonCavern> &options = cavernOf(index);
        if (!options) return;
        Ground ground = groundOf(index);
        int width = ground.right - ground.left + 1;
        int height = ground.bottom - ground.top + 1;
        Cells<int> open = caveNoise(width + 2, height + 2, 1, options->open, rng_);
        int main = numberPieces(open, 12);
        if (main == 0) return;
        tunnel(open, main);
        newRegion();
        for (int y = 1; y <= height; y++) {
            for (int x = 1; x <= width; x++) {
                Point at{ground.left + x - 1, ground.top + y - 1};
                kept_.at(at) = kCavern;
                if (open.at(x, y) == main) carve(at);
            }
        }
        chambers(index, ground, *options);
    }

    // The largest squares of a cavern first, then smaller ones.
    void chambers(int index, const Ground &ground, const DungeonCavern &options) {
        for (int side = std::max(options.least, options.chamber); side >= options.least; side -= 2) {
            for (int y = ground.top; y + side <= ground.bottom + 1; y++) {
                for (int x = ground.left; x + side <= ground.right + 1; x++) {
                    if (isApart(x, y, side, side) && isWide(x, y, side)) {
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

    // How often a corridor turns at a cell.
    double windingAt(Point p) const {
        for (const DungeonQuarter &quarter : options_.quarters) {
            if (p.x >= quarter.x && p.y >= quarter.y && p.x < quarter.x + quarter.width && p.y < quarter.y + quarter.height) {
                return ownOr(quarter.winding, options_.winding);
            }
        }
        return options_.winding;
    }

    void maze(Point start) {
        auto canCarve = [&](Point p, Point d) {
            Point to{p.x + d.x * 2, p.y + d.y * 2};
            return to.x >= 1 && to.y >= 1 && to.x <= right_ && to.y <= bottom_ && !isOpen(to) && kept_.at(to) == kFree;
        };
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
            bool on = last >= 0 && std::find(ways.begin(), ways.end(), last) != ways.end() && rng_.unit() >= windingAt(cell);
            if (!on) last = ways[static_cast<std::size_t>(rng_.between(0, static_cast<std::int64_t>(ways.size()) - 1))];
            Point d = kStraight[last];
            carve({cell.x + d.x, cell.y + d.y});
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

    Rng &rng_;
    const DungeonOptions &options_;
    int width_;
    int height_;
    int right_;  // The last odd column and row that can be open.
    int bottom_;
    Dungeon out_;
    Cells<int> regions_;  // The region of every open cell, -1 for rock.
    int regionCount_ = 0;
    Cells<int> kept_;      // See Kept.
    long long areas_ = 0;  // Of all the quarters.
};

}  // namespace

Dungeon dungeon(int width, int height, Rng &rng, const DungeonOptions &options) {
    return Digger(width, height, rng, options).dig();
}

Field blob(int width, int height, Rng &rng) {
    Cells<int> open = caveNoise(width, height, 1, 0.55, rng);
    return marked(open, numberPieces(open, 1));
}

}  // namespace lucerna
