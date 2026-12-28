#include "painter.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <numbers>
#include <utility>

namespace lucerna {

namespace {

// How bright the three faces the eye sees are, in hundredths: the top, the
// one toward y and the one toward x; and of what glows or drifts, which has
// no hard faces.
constexpr int kFaces[3] = {100, 80, 62};
constexpr int kSoftFaces[3] = {100, 96, 90};
// How much of glass, a cloud or shade shows before what is behind it, in
// 256ths, and the colour of that shade.
constexpr int kVeil = 141;
constexpr std::uint32_t kDark = 0xff0a0a12U;
// How many blocks above the ground there would be no light left.
constexpr int kReach = 20;
// The light that comes from above where nothing stands about, and how many
// sixteenths of it the darkest corner has left.
constexpr int kBright = 1024;
constexpr int kDim = 4;
// How many voxels over the ground lamps hang; how far before a voxel their light is
// asked for; how much light is of none of them, where one that is white gives 1
// right under it; how much of the light on a block, of 256, what no lamp gets to
// goes without, if all of it is of lamps; how many times as much of theirs a rim
// gets; and how far behind a lamp a side on its own cell is still lit.
constexpr double kHangs = 48;
constexpr double kBefore = 0.25;
constexpr double kStray = 0.1;
constexpr double kDeep = 128;
constexpr double kGlint = 1.6;
constexpr double kBehind = 8;
// How much water keeps of red, green and blue, 256 for all of it, is one number:
// each of them so many bits of it.
constexpr int kKept = 10;
std::uint32_t kept(std::uint32_t keeps, int channel) { return keeps >> (2 - channel) * kKept & ((1U << kKept) - 1); }
// How much of what stands behind it water mirrors, of 256; how many voxels aside
// that is where it is calm, by its rows, four in a line, so that it is never quite
// even; how many where a ring stirs it, every other two rows to the other side;
// and how many at the most.
constexpr std::uint32_t kMirror = 120;
constexpr int kRipple[16] = {0, 0, 1, 1, 1, 0, 0, -1, -1, 0, 0, 1, 0, 0, -1, -1};
constexpr int kStir = 3;
constexpr int kAside = 6;
// How many voxels under the face of a water, that is so high above the ground,
// what it mirrors is found, as that is drawn as the lowest water shows it; and from
// where on that is what is over such a water alone, 0 for all about as high as the
// ground, up to so many voxels.
constexpr int imageOf(int face) { return 2 * std::max(0, face + 2); }
constexpr int kNear = 4;
constexpr int ownOf(int under) { return under > kNear ? under : 0; }
// How many sprites are kept whatever they are, and for how many paintings
// one that does not show is, when there are more.
constexpr std::size_t kMany = 800;
constexpr std::uint64_t kLong = 200;
// How high above a model's foot what stains it can land.
constexpr int kSpill = kCellVoxels;
// The sides toward which the three faces look.
constexpr int kToward[3][3] = {{0, 0, 1}, {0, 1, 0}, {1, 0, 0}};

// A place in a list, worked out of whole numbers.
std::size_t place(int index) { return static_cast<std::size_t>(index); }

// What two numbers come to, mixed so that either tells (FNV-1a, by words).
std::uint64_t mixed(std::uint64_t sum, std::uint64_t value) {
    sum = (sum ^ value) * 0x100000001b3U;
    return sum ^ (sum >> 29);
}

// Two whole numbers as one.
std::uint64_t paired(int one, int other) { return static_cast<std::uint64_t>(static_cast<std::uint32_t>(one)) << 32 | static_cast<std::uint32_t>(other); }

int brightness(int r, int g, int b) { return (r * 77 + g * 151 + b * 28) >> 8; }

// A colour with so much of another, of 256, over it.
std::uint32_t laid(std::uint32_t behind, std::uint32_t over, std::uint32_t share) {
    std::uint32_t both = 0xff000000U;
    for (int shift = 0; shift < 24; shift += 8) both |= (((behind >> shift) & 0xff) * (256 - share) + ((over >> shift) & 0xff) * share) >> 8 << shift;
    return both;
}

// Where a number is of so many that go round, below 0 too, and how often it went.
int around(int number, int many) { return ((number % many) + many) % many; }
int rounds(int number, int many) { return (number - around(number, many)) / many; }

// How far a ring has run at a step of it, a step for each tick, and how far it
// does at all, both in voxels.
double front(const Ring &ring, long step) { return ring.from + 1 + static_cast<double>(step) * (1 + 2 * ring.strength); }
double most(const Ring &ring) { return 44 * ring.strength * ring.strength; }
// The step a ring is at, below 0 while none of it is there.
int stepOf(const Ring &ring, long tick) {
    long step = tick - ring.late;
    if (ring.every > 0) step = (step % ring.every + ring.every) % ring.every;
    return step < 0 || front(ring, step) >= most(ring) ? -1 : static_cast<int>(step);
}

// The pixels of the three faces of a voxel, from the top corner of its top
// face. A pixel is of the face its middle is in, so that voxels side by side
// leave no gap and share no pixel. A voxel may stand on half a pixel where
// the scale is odd.
struct Stamp {
    std::vector<std::pair<int, int>> pixels[3];
};

Stamp stampOf(int scale, bool half) {
    Stamp stamp;
    if (scale == 1) {
        // At one pixel a voxel, every other top would have two pixels and the
        // rest none: each has one, and the second fills what a voxel beside
        // it would cover, were there one.
        stamp.pixels[0] = {{0, 0}};
        if (!half) stamp.pixels[0].emplace_back(-1, 0);
        stamp.pixels[1] = {{-1, 1}};
        stamp.pixels[2] = {{0, 1}};
        return stamp;
    }
    double s = scale;
    for (int py = 0; py <= 2 * scale; py++) {
        for (int px = -scale; px < scale; px++) {
            double x = px + 0.5;
            double y = py + 0.5 - (half ? 0.5 : 0);
            auto in = [](double value) { return value >= 0 && value < 1; };
            // The top: a diamond, twice as wide as high.
            double along = (x / s + 2 * y / s) / 2;
            double across = (2 * y / s - x / s) / 2;
            if (in(along) && in(across)) {
                stamp.pixels[0].emplace_back(px, py);
                continue;
            }
            // The sides hang under its two lower edges.
            double u = std::abs(x) / s;
            if (u < 1 && in((y - s * (1 - u / 2)) / s)) stamp.pixels[x < 0 ? 1 : 2].emplace_back(px, py);
        }
    }
    return stamp;
}

}  // namespace

// What stands on the ground stands out from it, whatever the colours of both:
// its upper edges are lit, and what shows right beside it is in shade, both a
// voxel wide. Marks the edges in the dots of a picture (none at 0 deep), and
// tells those of the shade. What glows needs none.
std::vector<Painter::Dot> Painter::raise(std::vector<Dot> &dots, int wide, int left, int above) const {
    std::vector<Dot> shade;
    int high = static_cast<int>(dots.size()) / wide;
    for (int y = scale_; y < high - scale_; y++) {
        for (int x = scale_; x < wide - scale_; x++) {
            Dot *dot = &dots[place(y * wide + x)];
            if (dot->depth != 0) {
                if (dot[-scale_ * wide].depth == 0) dot->matter |= kEdge;
                continue;
            }
            Dot around{};
            for (int beside : {-scale_ * wide, -scale_, scale_, scale_ * wide}) {
                if (dot[beside].depth > around.depth && (dot[beside].matter & kGlow) == 0) around = dot[beside];
            }
            if (around.depth == 0) continue;
            around.x = static_cast<std::int16_t>(x - left);
            around.y = static_cast<std::int16_t>(y - above);
            around.matter = kAround;
            shade.push_back(around);
        }
    }
    return shade;
}

// A model as the eye sees it: the nearest solid dot of each pixel, and the
// nearest that is seen through, if that is nearer.
Painter::Sprite Painter::draw(const Scene &scene, const Standing &one) const {
    constexpr int kSide = kCellVoxels;
    const Placed &thing = *one.thing;
    const Model &model = thing.model < 0 ? pane_ : scene.models[place(thing.model)];
    const std::vector<Voxel> &own = model.voxels(one.frame);
    // (Seen from below nothing is stained, and nothing stands out.)
    const Model *stain = thing.stain < 0 || one.mirrored ? nullptr : &scene.models[place(thing.stain)];
    const bool stands = thing.z > -kUnder && !one.mirrored;
    auto spot = [](int x, int y, int z) { return place((z * kSide + y) * kSide + x); };
    // 0 for nothing, else the colour's number; and the voxels turned. Over
    // the highest there is one layer of air, if there is room.
    int tall = 1;
    for (const Voxel &voxel : own) tall = std::max(tall, std::min(voxel.z + 2, kMostHigh));
    // How high a layer of it is as it stands, or that as it is seen upside down.
    auto height = [&](int z) { return one.mirrored ? tall - 1 - z : z; };
    Sprite sprite;
    sprite.tall = tall;
    sprite.body.from = {kSide, kSide, tall};
    std::vector<std::uint8_t> body(place(kSide * kSide * tall), 0);
    auto row = [](int y, int z) { return place(z * kSide + y); };
    Rows open(place(kSide * tall), ~0U);
    std::vector<Voxel> voxels;
    for (const Voxel &whole : own) {
        Voxel voxel = turned(whole, thing.turn);
        voxel.z = static_cast<std::uint8_t>(height(voxel.z));
        body[spot(voxel.x, voxel.y, voxel.z)] = voxel.color;
        if (!through(model.paint(voxel.color).matter)) open[row(voxel.y, voxel.z)] &= ~(1U << voxel.x);
        if (!model.holds(whole)) continue;
        voxels.push_back(voxel);
        for (std::size_t i = 0; i < 3; i++) {
            const int at = std::array<int, 3>{voxel.x, voxel.y, height(voxel.z)}[i];
            sprite.body.from[i] = std::min(sprite.body.from[i], at);
            sprite.body.to[i] = std::max(sprite.body.to[i], at + 1);
        }
    }
    auto at = [&](int x, int y, int z) -> int {
        if (x < 0 || y < 0 || z < 0 || x >= kSide || y >= kSide || z >= tall) return 0;
        return body[spot(x, y, z)];
    };

    // What air reaches is outside; all else is solid, though a file holds
    // only the voxels that can be seen.
    const Rows air = aired(open);
    for (std::uint32_t of : air) sprite.body.solid.push_back(~of);
    for (int i = 0; i < kFlat; i++) {
        const Voxel whole{static_cast<std::uint8_t>(i % kCellBlocks * kBlockVoxels), static_cast<std::uint8_t>(i / kCellBlocks * kBlockVoxels)};
        if (!model.holds(whole)) continue;
        const Voxel voxel = turned(whole, thing.turn);
        const int column = voxel.x / kBlockVoxels;
        const int line = voxel.y / kBlockVoxels;
        for (int z = 0; z < tall; z++) {
            for (int j = 0; j < kBlockVoxels; j++) {
                std::uint32_t solid = ~air[row(line * kBlockVoxels + j, z)] >> (column * kBlockVoxels);
                sprite.solid[place((z / kBlockVoxels * kCellBlocks + line) * kCellBlocks + column)] += static_cast<std::uint8_t>(std::popcount(solid & ((1U << kBlockVoxels) - 1)));
            }
        }
    }

    // A stain falls from above: in each column it colours the highest voxel
    // it can land on, a blade of grass, a step or the ground.
    std::vector<std::uint8_t> stained(body.size(), 0);
    if (stain != nullptr) {
        for (Voxel drop : stain->voxels(0)) {
            drop = turned(drop, thing.stainTurn);
            for (int z = std::min(kSpill, tall - 1) - 1; z >= 0; z--) {
                if (((~air[row(drop.y, z)] & air[row(drop.y, z + 1)]) >> drop.x & 1) == 0) continue;
                stained[spot(drop.x, drop.y, z)] = drop.color;
                break;
            }
        }
    }

    // The dots, the nearest of each pixel: solid ones and those seen through.
    int wide = 2 * kSide * scale_ + 2;
    int high = (kSide + tall) * scale_ + 2 * scale_ + 2;
    int left = wide / 2;
    int above = tall * scale_;
    std::vector<Dot> nearest[2];
    for (std::vector<Dot> &dots : nearest) dots.assign(static_cast<std::size_t>(wide) * high, Dot{});
    const Stamp stamps[2] = {stampOf(scale_, false), stampOf(scale_, true)};
    std::vector<std::uint8_t> shows(voxels.size(), 0);  // Which faces of each voxel do.
    for (std::size_t i = 0; i < voxels.size(); i++) {
        const Voxel &voxel = voxels[i];
        std::uint8_t over = stained[spot(voxel.x, voxel.y, voxel.z)];
        const Paint &paint = over == 0 ? model.paint(voxel.color) : stain->paint(over);
        bool glass = through(paint.matter);
        int twice = (voxel.x + voxel.y) * scale_ - 2 * (voxel.z + 1) * scale_;
        int px = (voxel.x - voxel.y) * scale_;
        int py = (twice - (twice & 1)) / 2;
        for (int face = 0; face < 3; face++) {
            int beside = at(voxel.x + kToward[face][0], voxel.y + kToward[face][1], voxel.z + kToward[face][2]);
            // A solid's face shows through what is before it.
            if (beside == 0 || (!glass && through(model.paint(static_cast<std::uint8_t>(beside)).matter))) shows[i] |= static_cast<std::uint8_t>(1 << face);
        }
        // (At the side of a cell what is there may go on in the next one.)
        const bool rim = !glass && !one.mirrored && (shows[i] & 1) != 0 && (((shows[i] & 2) != 0 && voxel.y + 1 < kSide) || ((shows[i] & 4) != 0 && voxel.x + 1 < kSide));
        for (int face = 0; face < 3; face++) {
            if ((shows[i] >> face & 1) == 0) continue;
            auto depth = static_cast<std::uint16_t>((voxel.x + voxel.y + voxel.z) * 4 + face + 1);
            for (auto [dx, dy] : stamps[twice & 1].pixels[face]) {
                Dot &dot = nearest[glass ? 1 : 0][place((py + dy + above) * wide + px + dx + left)];
                if (dot.depth >= depth) continue;
                dot = {static_cast<std::int16_t>(px + dx), static_cast<std::int16_t>(py + dy), depth, paint.r, paint.g, paint.b,
                       static_cast<std::uint8_t>(paint.matter | (rim ? kRim : 0)), static_cast<std::uint16_t>(i)};
            }
        }
    }
    if (stands) sprite.dots = raise(nearest[0], wide, left, above);
    auto around = static_cast<std::ptrdiff_t>(sprite.dots.size());
    for (std::size_t i = 0; i < nearest[0].size(); i++) {
        if (nearest[0][i].depth != 0) sprite.dots.push_back(nearest[0][i]);
        if (nearest[1][i].depth > nearest[0][i].depth) {
            sprite.dots.push_back(nearest[1][i]);
            if (nearest[1][i].matter == kGlass) sprite.clear = std::max(sprite.clear, height(voxels[nearest[1][i].facet].z));
        }
    }
    std::inplace_merge(sprite.dots.begin(), sprite.dots.begin() + around, sprite.dots.end(), [](const Dot &one, const Dot &other) { return one.y < other.y; });
    // (Only the voxels that show are kept.)
    std::vector<int> facets(voxels.size(), -1);
    for (Dot &dot : sprite.dots) {
        sprite.left = std::min<int>(sprite.left, dot.x);
        sprite.right = std::max<int>(sprite.right, dot.x);
        int &facet = facets[dot.facet];
        if (facet < 0) {
            facet = static_cast<int>(sprite.facets.size());
            const Voxel &voxel = voxels[dot.facet];
            sprite.facets.push_back({voxel.x, voxel.y, static_cast<std::int8_t>(height(voxel.z)), shows[dot.facet]});
        }
        dot.facet = static_cast<std::uint16_t>(facet);
    }
    if (!sprite.dots.empty()) {
        sprite.top = sprite.dots.front().y;
        sprite.bottom = sprite.dots.back().y;
    }
    for (int i = 0; i < static_cast<int>(sprite.dots.size()); i++) {
        while (sprite.top + static_cast<int>(sprite.lines.size()) <= sprite.dots[place(i)].y) sprite.lines.push_back(i);
    }
    sprite.lines.push_back(static_cast<int>(sprite.dots.size()));
    return sprite;
}

// Finds the sprites of all of these: those that are not there yet are drawn.
void Painter::find(const Scene &scene, std::vector<Standing> &all) {
    std::vector<Standing> fresh;
    for (Standing &one : all) {
        const Placed &thing = *one.thing;
        // (A model has at most kMostFrames, 2^12, and there are fewer than 2^22.
        // All that reaches down to the depth of the ground is ground.)
        std::uint64_t key = static_cast<std::uint64_t>(thing.z > -kUnder) << 63 | static_cast<std::uint64_t>(one.mirrored) << 62 |
                            static_cast<std::uint64_t>(thing.stain + 1) << 40 | static_cast<std::uint64_t>(thing.model + 1) << 18 |
                            static_cast<std::uint64_t>(one.frame << 6 | thing.stainTurn << 3 | thing.turn);
        auto [found, missing] = sprites_.try_emplace(key);
        found->second.shown = paints_;
        found->second.key = key;
        one.sprite = &found->second;
        if (missing) fresh.push_back(one);
    }
    crew_.share(static_cast<int>(fresh.size()), [&](int i) {
        const Standing &one = fresh[place(i)];
        const std::uint64_t key = one.sprite->key;
        *one.sprite = draw(scene, one);
        one.sprite->shown = paints_;
        one.sprite->key = key;
    });
}

std::pair<int, int> Painter::block(const Placed &thing) {
    auto nearest = [](int cell, int beside) { return (cell - 1) * kCellBlocks + (kCellVoxels + beside + kBlockVoxels / 2) / kBlockVoxels; };
    return {nearest(thing.x, thing.dx), nearest(thing.y, thing.dy)};
}

// What a block has of a field of the level, which runs on between the middles
// of the four cells around it.
std::array<double, 3> between(const Cells<std::array<float, 3>> &field, const std::pair<int, int> &first, int spot) {
    const int column = first.first + spot % kCellBlocks;
    const int row = first.second + spot / kCellBlocks;
    double x = (column + 0.5) / kCellBlocks - 0.5;
    double y = (row + 0.5) / kCellBlocks - 0.5;
    int x0 = static_cast<int>(std::floor(x));
    int y0 = static_cast<int>(std::floor(y));
    std::array<double, 3> sum{};
    double weight = 0;
    for (int k = 0; k < 4; k++) {
        const Point at{x0 + (k & 1), y0 + (k >> 1)};
        if (!field.inside(at)) continue;
        double part = ((k & 1) ? x - x0 : 1 - (x - x0)) * ((k >> 1) ? y - y0 : 1 - (y - y0));
        for (std::size_t c = 0; c < 3; c++) sum[c] += field.at(at)[c] * part;
        weight += part;
    }
    // (The colours as they are, where none is said.)
    for (double &value : sum) value = weight > 0 ? value / weight : field.all().empty() ? 1 : 0;
    return sum;
}

// The light on every block that something lit stands on: the level's, one of a
// cell, runs from the middle of one to the next in steps; and less of it comes
// down where something stands about. Sight ends softly: from the middle of a
// cell on, the ground is more and more as it is in memory, if the next one is
// only that.
void Painter::shade(const Scene &scene, const std::vector<Standing> &all) {
    shades_.clear();
    for (const Placed &thing : scene.things) {
        if (thing.look == Look::kLit) shades_[block(thing)];
    }
    if (shades_.empty()) return;

    // How full each block is, 64 for all of it: of a rectangle with all of
    // these in it and, as what stands beside them shades them too, a cell more
    // to each side.
    auto [left, top] = shades_.begin()->first;
    auto [right, bottom] = shades_.rbegin()->first;
    for (const auto &[first, shade] : shades_) {
        top = std::min(top, first.second);
        bottom = std::max(bottom, first.second);
    }
    left -= kCellBlocks;
    top -= kCellBlocks;
    int wide = right + 2 * kCellBlocks - left;
    int high = bottom + 2 * kCellBlocks - top;
    std::size_t flat = static_cast<std::size_t>(wide) * high;
    std::vector<std::uint8_t> full(flat * kLayers, 0);
    for (const Standing &one : all) {
        const Placed &thing = *one.thing;
        auto [column, row] = block(thing);
        column -= left;
        row -= top;
        if (thing.look == Look::kFelt || column < 0 || row < 0 || column + kCellBlocks > wide || row + kCellBlocks > high) continue;
        int lift = (thing.z + kUnder) / kBlockVoxels;
        for (int layer = std::max(0, -lift); layer < kLayers && layer + lift < kLayers; layer++) {
            std::uint8_t *to = full.data() + flat * place(layer + lift) + place(row * wide + column);
            const std::uint8_t *from = one.sprite->solid.data() + layer * kFlat;
            for (int y = 0; y < kCellBlocks; y++, to += wide, from += kCellBlocks) {
                for (int x = 0; x < kCellBlocks; x++) to[x] = static_cast<std::uint8_t>(std::min(64, to[x] + from[x]));
            }
        }
    }

    // The light comes from above: what is solid keeps it, and with every
    // layer the rest falls it spreads to all sides. So what is high has a
    // wide soft shade at its foot, and what is low a narrow one.
    std::vector<std::uint16_t> sky(flat, kBright);
    std::vector<std::uint16_t> past(flat, kBright);
    std::vector<std::uint16_t> line(flat, 4 * kBright);
    for (int layer = kLayers; layer-- > 0;) {
        const std::uint8_t *over = layer + 1 < kLayers ? full.data() + flat * place(layer + 1) : nullptr;
        if (over != nullptr) {
            for (std::size_t i = 0; i < flat; i++) past[i] = static_cast<std::uint16_t>(sky[i] * (64 - over[i]) >> 6);
            for (std::size_t i = 1; i + 1 < flat; i++) line[i] = static_cast<std::uint16_t>(past[i - 1] + 2 * past[i] + past[i + 1]);
            for (std::size_t i = place(wide); i + place(wide) < flat; i++) sky[i] = static_cast<std::uint16_t>((line[i - place(wide)] + 2 * line[i] + line[i + place(wide)]) >> 4);
        }
        for (auto &[first, shade] : shades_) {
            std::size_t corner = place((first.second - top) * wide + first.first - left);
            for (int spot = 0; spot < kFlat; spot++) {
                std::size_t at = corner + place(spot / kCellBlocks * wide + spot % kCellBlocks);
                // Only what has air over it: a wall keeps its bricks.
                int open = over == nullptr || over[at] < 24 ? kDim + ((16 - kDim) * sky[at] + kBright / 2) / kBright : 16;
                shade.open[place(layer * kFlat + spot)] = static_cast<std::uint8_t>(open * 16 - 1);
            }
        }
    }

    // Of every cell of the level, whether it is a memory, and whether it is known.
    int across = 0;
    int down = 0;
    for (const Placed &thing : scene.things) {
        across = std::max(across, thing.x + 1);
        down = std::max(down, thing.y + 1);
    }
    Cells<std::array<float, 3>> known{across, down};
    for (const Placed &thing : scene.things) {
        if (thing.z <= -kUnder && known.inside({thing.x, thing.y})) known.at(thing.x, thing.y) = {thing.look == Look::kMemory ? 1.0F : 0.0F, 1.0F, 0.0F};
    }

    std::vector<Lit> lamps;
    for (const Lamp &lamp : scene.lamps) {
        const int reach = static_cast<int>(std::ceil(lamp.light.radius));
        const Point at{lamp.light.at.x * kCellBlocks - left, lamp.light.at.y * kCellBlocks - top};
        if (at.x < -reach * kCellBlocks || at.y < -reach * kCellBlocks || at.x > wide + reach * kCellBlocks || at.y > high + reach * kCellBlocks) continue;
        lamps.push_back({&lamp, fieldOfView(scene.opaque, lamp.light.at, reach)});
    }
    std::vector<std::pair<const std::pair<int, int>, Shade> *> places;
    for (auto &one : shades_) places.push_back(&one);
    crew_.share(static_cast<int>(places.size()), [&](int i) {
        auto &[first, shade] = *places[place(i)];
        for (int spot = 0; spot < kFlat; spot++) {
            const std::array<double, 3> about = between(known, first, spot);
            std::uint16_t &past = shade.past[place(spot)];
            past = static_cast<std::uint16_t>(about[1] > 0 ? std::min(256.0, std::round(512 * about[0] / about[1])) : 0);
            shade.sum = mixed(shade.sum, past);
            std::array<double, 3> sum = between(scene.light, first, spot);
            double most = std::max({sum[0], sum[1], sum[2]});
            // How bright it is goes in steps, so that the light too is on
            // the grid; its hue does not, or the steps would be motley.
            double step = most > 0 ? std::round(most * 12) / 12 / most : 0;
            for (std::size_t c = 0; c < 3; c++) {
                shade.light[static_cast<std::size_t>(spot)][c] = static_cast<std::uint16_t>(std::clamp(std::round(sum[c] * step * 256), 0.0, 1024.0));
            }
        }
        shine(lamps, first, shade);
        for (const auto &light : shade.light) shade.sum = mixed(shade.sum, (static_cast<std::uint64_t>(light[0]) << 32) | (static_cast<std::uint64_t>(light[1]) << 16) | light[2]);
        for (std::size_t i = 0; i < shade.open.size(); i += 8) {
            std::uint64_t eight = 0;
            std::memcpy(&eight, shade.open.data() + i, 8);
            shade.sum = mixed(shade.sum, eight);
        }
    });
}

// The first of the blocks below a lamp; and whether something is under it, by the
// first of its own: no farther beside it than half a cell, as whoever takes a lamp
// along is while it goes from cell to cell.
std::pair<int, int> below(const Lamp &lamp) { return {lamp.light.at.x * kCellBlocks, lamp.light.at.y * kCellBlocks}; }
bool isUnder(const Lamp &lamp, const std::pair<int, int> &first) {
    const auto [column, row] = below(lamp);
    return std::max(std::abs(first.first - column), std::abs(first.second - row)) <= kCellBlocks / 2;
}

// How much of the light on the blocks of a place comes from each lamp and gets to
// each face of a voxel there: the less, the more aslant it falls on a side, and
// none to one that looks away from it; and more than all of it to a rim, which
// glints.
void Painter::shine(const std::vector<Lit> &lamps, const std::pair<int, int> &first, Shade &shade) {
    const Point cell{rounds(first.first + kCellBlocks / 2, kCellBlocks), rounds(first.second + kCellBlocks / 2, kCellBlocks)};
    std::array<double, kFlat> all{};
    all.fill(kStray);
    std::vector<std::array<double, kFlat>> bright;
    auto way = [&](const Lamp &lamp, int spot) {
        // (Whatever is under it is lit as if it stood there.)
        const auto [column, row] = isUnder(lamp, first) ? below(lamp) : first;
        const Point at{column + spot % kCellBlocks, row + spot / kCellBlocks};
        return std::pair{lamp.x - (at.x + 0.5) * kBlockVoxels, lamp.y - (at.y + 0.5) * kBlockVoxels};
    };
    for (const auto &[lit, cells] : lamps) {
        if (!cells.inside(cell) || cells.at(cell) == 0) continue;
        const Lamp &lamp = *lit;
        const double full = brightness(lamp.light.color.r, lamp.light.color.g, lamp.light.color.b) / 255.0;
        shade.beams.push_back({&lamp});
        std::array<double, kFlat> &from = bright.emplace_back();
        for (int spot = 0; spot < kFlat; spot++) {
            const auto [dx, dy] = way(lamp, spot);
            from[place(spot)] = full * lamp.light.strength(std::sqrt(dx * dx + dy * dy) / kCellVoxels);
            all[place(spot)] += from[place(spot)];
        }
        for (std::uint64_t part : {std::bit_cast<std::uint64_t>(lamp.x), std::bit_cast<std::uint64_t>(lamp.y), std::bit_cast<std::uint64_t>(lamp.light.radius), std::bit_cast<std::uint64_t>(full)}) {
            shade.sum = mixed(shade.sum, part);
        }
    }
    for (auto &face : shade.falls) face.fill(256);
    for (std::size_t i = 0; i < shade.beams.size(); i++) {
        Beam &beam = shade.beams[i];
        // (What is right under it is lit from all about, but not what looks out of the
        // cell.)
        const bool under = isUnder(*beam.lamp, first);
        for (int spot = 0; spot < kFlat; spot++) {
            const std::size_t at = place(spot);
            const auto [dx, dy] = way(*beam.lamp, spot);
            const double far = std::sqrt(dx * dx + dy * dy + kHangs * kHangs);
            const double part = kDeep * bright[i][at] / all[at];
            auto side = [&](double toward) {
                if (under && toward > -kBehind) return 1.0;
                return toward > 0 ? std::min(1.0, 0.3 + 1.1 * toward / far) : 0;
            };
            const double shares[4] = {1, side(dy), side(dx), kGlint};
            for (std::size_t face = 0; face < 4; face++) {
                beam.falls[face][at] = static_cast<std::uint16_t>(std::lround(part * shares[face]));
                shade.falls[face][at] = static_cast<std::uint16_t>(shade.falls[face][at] + beam.falls[face][at] - beam.falls[0][at]);
            }
        }
    }
}

Place Painter::Standing::place() const { return {static_cast<double>(thing->x * kCellVoxels + thing->dx), static_cast<double>(thing->y * kCellVoxels + thing->dy), static_cast<double>(thing->z)}; }

// Finds what of those that are lit a lamp does not get to, as something of all
// stands before it: what is not known from before is worked out, voxel by voxel.
void Painter::cast(const Scene &scene, const std::vector<Standing> &all, std::vector<Standing> &lit) {
    std::vector<const Standing *> casters;
    for (const Standing &one : all) {
        const Placed &thing = *one.thing;
        if (thing.model >= 0 && scene.models[place(thing.model)].casts && thing.look != Look::kFelt) casters.push_back(&one);
    }
    // Those of them that cast a shade in the light of a lamp, found once it is asked.
    // (Not whoever is right under it.)
    std::unordered_map<const Lamp *, std::vector<Before>> about;
    auto near = [&](const Lamp &lamp) -> const std::vector<Before> & {
        const auto [found, fresh] = about.try_emplace(&lamp);
        const double reach = (lamp.light.radius + 1) * kCellVoxels;
        const Box around{{lamp.x - reach, lamp.y - reach, 0}, {lamp.x + reach, lamp.y + reach, kHangs}};
        for (std::size_t i = 0; fresh && i < casters.size(); i++) {
            const auto part = shades(casters[i]->sprite->body, casters[i]->place(), {lamp.x, lamp.y, kHangs}, around);
            if (part && !isUnder(lamp, block(*casters[i]->thing))) found->second.push_back({casters[i], *part});
        }
        return found->second;
    };
    auto told = [](std::uint64_t sum, const Standing &one) {
        const Placed &thing = *one.thing;
        return mixed(mixed(mixed(mixed(sum, one.sprite->key), paired(thing.x, thing.y)), paired(thing.dx, thing.dy)), static_cast<std::uint32_t>(thing.z));
    };
    struct Missing {
        const Standing *one;
        const Lamp *lamp;
        std::vector<Before> before;
        std::vector<bool> *facets;
    };
    std::vector<Missing> missing;
    for (Standing &one : lit) {
        const Placed &thing = *one.thing;
        if (thing.look != Look::kLit) continue;
        // (All places that its voxels are asked at.)
        Box box{one.place(), one.place()};
        for (std::size_t i = 0; i < 3; i++) {
            box.from[i] += one.sprite->body.from[i];
            box.to[i] += one.sprite->body.to[i] + kBefore;
        }
        for (Place *end : {&box.from, &box.to}) (*end)[2] = std::max((*end)[2], kBefore);
        for (const Beam &beam : shades_.at(block(thing)).beams) {
            const Lamp &lamp = *beam.lamp;
            std::vector<Before> before;
            std::uint64_t sum = mixed(mixed(told(0, one), std::bit_cast<std::uint64_t>(lamp.x)), std::bit_cast<std::uint64_t>(lamp.y));
            for (const auto &[other, all] : near(lamp)) {
                // (Nothing on a cell takes light from someone or something there.)
                if (!all.meets(box) || (thing.z > -kUnder && thing.x == other->thing->x && thing.y == other->thing->y)) continue;
                const auto part = shades(other->sprite->body, other->place(), {lamp.x, lamp.y, kHangs}, box);
                if (!part) continue;
                before.push_back({other, *part});
                sum = told(sum, *other);
            }
            if (before.empty()) continue;
            auto [found, fresh] = darks_.try_emplace(sum);
            found->second.shown = paints_;
            if (fresh) missing.push_back({&one, &lamp, std::move(before), &found->second.facets});
            one.casts.push_back({&beam, &found->second.facets, sum});
        }
    }
    crew_.share(static_cast<int>(missing.size()), [&](int i) {
        const Missing &dark = missing[place(i)];
        *dark.facets = behind(*dark.one, *dark.lamp, dark.before);
    });
}

// Which facets of a thing are behind others, as a lamp shines.
std::vector<bool> Painter::behind(const Standing &one, const Lamp &lamp, const std::vector<Before> &before) {
    const Place corner = one.place();
    std::vector<bool> dark;
    dark.reserve(one.sprite->facets.size());
    for (const Facet &facet : one.sprite->facets) {
        // From right before its top, or before its sides if that does not show; and what
        // is under the ground from right over that, where its light comes in.
        Place from{corner[0] + facet.x + 0.5, corner[1] + facet.y + 0.5, corner[2] + facet.high + 0.5};
        for (std::size_t face = 0; face < 3; face++) {
            const bool asks = (facet.faces >> face & 1) != 0 && (face == 0 || (facet.faces & 1) == 0);
            for (std::size_t i = 0; asks && i < 3; i++) from[i] += (0.5 + kBefore) * kToward[face][i];
        }
        from[2] = std::max(from[2], kBefore);
        dark.push_back(std::any_of(before.begin(), before.end(), [&](const Before &other) {
            if (!other.part.meets({from, from})) return false;
            const Place at = other.one->place();
            return stops(other.one->sprite->body, {from[0] - at[0], from[1] - at[1], from[2] - at[2]}, {lamp.x - at[0], lamp.y - at[1], kHangs - at[2]});
        }));
    }
    return dark;
}

// How much of the light on its block gets to a dot, of 256: that of every lamp, if
// nothing stands before its voxel.
int Painter::falls(const Dot &dot, const Facet &facet, const Shown &one) const {
    // (Into the ground light comes from right over it. All faces of a voxel on a rim
    // are as bright.)
    const std::size_t face = facet.high + one.thing->z < 0 ? 0 : (dot.matter & kRim) != 0 ? 3 : (dot.depth - 1) & 3;
    // (And whoever stands on a cell is lit as its middle is.)
    const std::size_t spot = place(one.thing->z > -kUnder ? kFlat / 2 + kCellBlocks / 2 : facet.spot());
    int falls = one.shade->falls[face][spot];
    for (const Cast &cast : *one.casts) {
        if ((*cast.facets)[dot.facet]) falls -= cast.beam->falls[face][spot];
    }
    return falls;
}

// What the water lets through on the blocks of every cell that has some.
void Painter::sink(const Scene &scene, const std::vector<Standing> &all) {
    waters_.clear();
    images_.clear();
    for (const Standing &one : all) {
        if (one.sprite->clear < 0 || one.thing->z > -kUnder) continue;
        auto [water, missing] = waters_.try_emplace(block(*one.thing));
        for (int spot = 0; missing && spot < kFlat; spot++) {
            std::uint32_t &keeps = water->second.keeps[place(spot)];
            keeps = 1;  // (So that it is never 0.)
            for (double part : between(scene.water, water->first, spot)) keeps = keeps << kKept | static_cast<std::uint32_t>(std::lround(part * 256));
            water->second.sum = mixed(water->second.sum, keeps);
        }
        if (one.thing->look == Look::kLit) water->second.shade = &shades_.at(water->first);
        // (A pool can stand in another, and is the higher then. What falls into a water
        // or hangs over it has no bed, and what grows in it is lower.)
        const int face = one.sprite->clear + one.thing->z;
        const bool bed = one.sprite->body.from[2] == 0;
        if (missing || (bed && face > water->second.face)) water->second.face = face;
        images_.insert(ownOf(imageOf(water->second.face)));
    }
}

// Whether a dot is of water: what the ground has of glass is.
bool Painter::isWater(const Dot &dot, const Placed &thing) { return dot.matter == kGlass && thing.z <= -kUnder; }

// The colour a dot of a thing shows in: by how the thing looks, what it is
// made of there, and the light on it.
std::uint32_t Painter::shown(const Dot &dot, const Shown &one) const {
    if (dot.matter == kAround) return kDark;
    const Placed &thing = *one.thing;
    const Shade *shade = one.shade;
    const Color *mark = one.mark;
    const Facet &facet = one.sprite->facets[dot.facet];
    const std::size_t spot = place(facet.spot());
    int face = (dot.depth - 1) & 3;
    int layer = std::clamp((facet.high + thing.z + kUnder) / kBlockVoxels, 0, kLayers - 1);
    int own[3] = {dot.r, dot.g, dot.b};
    if (isWater(dot, thing)) {
        for (int c = 0; c < 3; c++) own[c] = own[c] * kept(one.water->keeps[spot], c) >> 8;
    }
    int r = 0, g = 0, b = 0;
    // As it would be with its colours in the light, or without.
    auto toned = [&](int red, int green, int blue, const int(&faces)[3]) {
        r = red * faces[face] / 100;
        g = green * faces[face] / 100;
        b = blue * faces[face] / 100;
    };
    int bright = brightness(own[0], own[1], own[2]);
    // How much of it is as it is remembered.
    const int past = thing.look == Look::kMemory ? 256 : shade != nullptr && thing.z <= -kUnder ? shade->past[spot]
                                                                                                : 0;
    if (thing.look == Look::kFelt) {
        r = std::min(255, (60 + bright) * 170 / 128);
        g = std::min(255, (60 + bright) * 96 / 128);
        b = std::min(255, (60 + bright) * 190 / 128);
    } else if (thing.look == Look::kStruck) {
        // Its forms are still told apart, its colours are not.
        int pale = 150 + bright / 3;
        toned(std::min(255, pale * 5 / 4), std::min(255, pale), pale * 4 / 5, kSoftFaces);
    } else if (past < 256) {
        if (thing.tint) {
            // Two parts of the tint to one of its own, as bright as it was.
            const int tint[3] = {thing.tint->r, thing.tint->g, thing.tint->b};
            // (No brighter than leaves it its hue.)
            int full = std::max({40, brightness(tint[0], tint[1], tint[2]), std::max({tint[0], tint[1], tint[2]}) * bright / 255});
            for (int c = 0; c < 3; c++) own[c] = (own[c] + 2 * std::min(255, tint[c] * bright / full)) / 3;
        }
        if ((dot.matter & kGlow) != 0) {
            toned(own[0], own[1], own[2], kSoftFaces);
        } else {
            const std::array<std::uint16_t, 3> &light = shade->light[spot];
            const int falls = this->falls(dot, facet, one);
            int lr = light[0] * falls >> 8;
            int lg = light[1] * falls >> 8;
            int lb = light[2] * falls >> 8;
            int strength = kFaces[face];
            if ((dot.matter & kCloud) != 0) {
                // A cloud takes the strength of the light, hardly its hue.
                int mean = (lr + lg + lb) / 3;
                lr = mean + (lr - mean) / 3;
                lg = mean + (lg - mean) / 3;
                lb = mean + (lb - mean) / 3;
                strength = kSoftFaces[face];
            }
            if ((dot.matter & kEdge) != 0) strength = strength * 3 / 2;
            // Lamps are carried low: the higher, the less light, so that the
            // tops of walls do not outshine the ground.
            strength = strength * (kReach - std::max(0, layer - kUnder / kBlockVoxels)) / kReach;
            // Shade is cool: the less light, the more of it is blue.
            strength = strength * (shade->open[place(layer * kFlat) + spot] + 1) / 100;
            int cool = (256 - std::min(256, strength)) / 8;
            r = std::min(255, (own[0] * lr * std::max(0, strength - cool / 3)) >> 16);
            g = std::min(255, (own[1] * lg * strength) >> 16);
            b = std::min(255, (own[2] * lb * (strength + cool)) >> 16);
        }
    }
    if (past > 0) {
        // Dim, in the colour of the dark, and what is near alike is as bright.
        // A third of its own hue is left, so that grass, water and stone are
        // told apart.
        const int lit[3] = {r, g, b};
        int step = std::min(bright, 200) / 16 * 16 * 3 / 4 + std::min(bright, 200) / 4;
        auto dim = [&](int dark, int own) { return std::max(0, dark * (step + 24) * 7 / 2560 + (own - bright) / 3); };
        toned(dim(dark_.r, own[0]), dim(dark_.g, own[1]), dim(dark_.b, own[2]), kFaces);
        r += (lit[0] - r) * (256 - past) / 256;
        g += (lit[1] - g) * (256 - past) / 256;
        b += (lit[2] - b) * (256 - past) / 256;
    }
    // The ground of a marked cell takes the hue of the mark, as bright
    // whether the mark is a dark or a light one of it.
    if (mark != nullptr && face == 0 && thing.z < 0 && thing.z >= -kUnder) {
        int most = std::max({1, static_cast<int>(mark->r), static_cast<int>(mark->g), static_cast<int>(mark->b)});
        r = (r + mark->r * 230 / most) / 2;
        g = (g + mark->g * 230 / most) / 2;
        b = (b + mark->b * 230 / most) / 2;
    }
    return 0xff000000U | static_cast<std::uint32_t>(r << 16 | g << 8 | b);
}

// Gives the dots of a thing on the lines from one to before another to `visit`,
// each with its column, how many lines after the first it is and how near.
template <typename Visit>
void Painter::eachDot(const Shown &one, int from, int to, Visit visit) const {
    const Sprite &sprite = *one.sprite;
    for (int y = std::max(from, one.top + sprite.top); y < std::min(to, one.top + sprite.bottom + 1); y++) {
        const int *line = &sprite.lines[place(y - one.top - sprite.top)];
        for (int i = line[0]; i < line[1]; i++) {
            const Dot &dot = sprite.dots[place(i)];
            visit(dot, one.left + dot.x, y - from, one.near + dot.depth);
        }
    }
}

// Draws what is on a row over what is `seen` there, where it is nearer: `lines` says
// where in that each patch begins, -1 for one that is not painted.
void Painter::blit(const Shown &one, int from, const std::vector<int> &lines, std::vector<Seen> &seen) const {
    const Placed &thing = *one.thing;
    eachDot(one, from, from + kPatch, [&](const Dot &dot, int x, int y, std::int32_t depth) {
        if (x < 0 || x >= wide_) return;
        const int line = lines[place(x / kPatch)];
        if (line < 0) return;
        Seen &there = seen[place((line + y) * kPatch + x % kPatch)];
        const bool water = isWater(dot, thing);
        const bool through = thing.look == Look::kFelt || (dot.matter & (kGlass | kCloud | kAround)) != 0;
        Image &veil = water ? there.water : there.veil;
        Image &nearest = through ? veil : there.solid;
        // (Of two as near, the one placed later, so drawn before, lies over
        // the other.)
        if (depth <= std::max(nearest.near, there.solid.near)) return;
        nearest = {depth, shown(dot, one)};
        if (water) there.keeps = one.water->keeps[place(one.sprite->facets[dot.facet].spot())];
    });
}

std::vector<std::uint32_t> Picture::pixels() const {
    std::vector<std::uint32_t> all;
    all.reserve(static_cast<std::size_t>(width) * height);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) all.push_back(canvas[static_cast<std::size_t>((top + y) % high) * wide + place((left + x) % wide)]);
    }
    return all;
}

Picture Painter::picture() const { return {width_, height_, around(left_, wide_), around(top_, high_), wide_, high_, pixels_.data()}; }

// (Patches side by side are one part, and so are as many under as many: a
// graphics card takes a few large parts sooner than many small ones.)
std::vector<Part> Painter::painted() const {
    std::vector<Part> parts;
    for (int row = 0; row < patchesHigh_; row++) {
        for (int column = 0; column < patchesWide_; column++) {
            int from = column;
            while (column < patchesWide_ && stale_[place(row * patchesWide_ + column)] != 0) column++;
            if (column == from) continue;
            Part part{from * kPatch, row * kPatch, (column - from) * kPatch, kPatch};
            auto over = std::find_if(parts.begin(), parts.end(), [&](const Part &one) { return one.x == part.x && one.width == part.width && one.y + one.height == part.y; });
            if (over == parts.end()) {
                parts.push_back(part);
            } else {
                over->height += kPatch;
            }
        }
    }
    return parts;
}

// The picture is so wide and high and begins at `left`, `top` from the
// level's corner.
void Painter::follow(int width, int height, int left, int top) {
    left_ = left;
    top_ = top;
    width_ = width;
    height_ = height;
    firstX_ = (left - around(left, kPatch)) / kPatch;
    firstY_ = (top - around(top, kPatch)) / kPatch;
    // (One more than fits, and one for where the first begins before it.)
    int wide = (width / kPatch + 2) * kPatch;
    int high = (height / kPatch + 2) * kPatch;
    if (wide == wide_ && high == high_) return;
    wide_ = wide;
    high_ = high;
    patchesWide_ = wide / kPatch;
    patchesHigh_ = high / kPatch;
    patches_.clear();
    stale_.assign(place(patchesWide_ * patchesHigh_), 0);
    std::size_t all = static_cast<std::size_t>(wide) * high;
    pixels_.assign(all, 0);
}

// The rings that run now.
std::vector<Painter::Swell> Painter::swells(const Scene &scene) const {
    std::vector<Swell> all;
    for (std::size_t i = 0; i < scene.rings.size(); i++) {
        const Ring &ring = scene.rings[i];
        const int step = frames_[scene.things.size() + i];
        const Point cell{static_cast<int>(std::lround(ring.x)), static_cast<int>(std::lround(ring.y))};
        const auto water = waters_.find({cell.x * kCellBlocks, cell.y * kCellBlocks});
        if (step < 0 || water == waters_.end()) continue;
        // It is the brightest where it runs toward the light.
        auto light = [&](int dx, int dy) {
            const Point at{cell.x + dx, cell.y + dy};
            if (!scene.light.inside(at)) return 0.0F;
            const auto &[red, green, blue] = scene.light.at(at);
            return red + green + blue;
        };
        // As it goes on gaps come into it, and at last it is but dashes.
        const double way = (front(ring, step) - ring.from) / (most(ring) - ring.from);
        Swell one{(ring.x + 0.5) * kCellVoxels, (ring.y + 0.5) * kCellVoxels, front(ring, step), 4 + 8 * ring.strength,
                  0.3 + 0.7 * ring.strength, light(1, 0) - light(-1, 0), light(0, 1) - light(0, -1),
                  4 * static_cast<int>(std::ceil(7 * ring.strength)), way > 0.4 ? (way > 0.7 ? 2 : 4) : 0, water->second.face, 0};
        for (double part : {one.x, one.y, one.front, one.crest, one.toX, one.toY, static_cast<double>(one.face)}) one.sum = mixed(one.sum, std::bit_cast<std::uint64_t>(part));
        all.push_back(one);
    }
    return all;
}

// Whether a ring stirs water on a patch, so many from the first that shows.
bool Painter::stirs(const Swell &swell, int column, int row) const {
    const int wet = wet_[patch(column, row)];
    if (wet == 0) return false;
    // The patch's middle on the face of the lowest water, by x less y and by both
    // together.
    const double across = (firstX_ + column + 0.5) * kPatch / scale_ - (swell.x - swell.y);
    const double down = 2 * ((firstY_ + row + 0.5) * kPatch / scale_ - 1) - (swell.x + swell.y);
    const double away = std::sqrt((across * across + down * down) / 2);
    // (Half a patch is so far at the most, and higher water is nearer to the eye.)
    const double half = 26.0 / scale_ + (wet - 1) / 1.4;
    return away - half <= swell.front && away + half >= swell.front - swell.stirs;
}

// The face of the water at a pixel, from the level's corner, that is so `near`.
Painter::Wave Painter::wave(int x, int y, std::int32_t near, const std::vector<const Swell *> &swells) const {
    // Which voxel of it that is: by its x, y and z together and by the pixel's
    // middle, its x and y together are `both`, and its x less its y is `less`.
    const int all = ((near - 1) >> 2) - (2 - farthest_) * kCellVoxels - kUnder;
    const int both = rounds(2 * (y + (all + 1) * scale_) + 1, 3 * scale_);
    int less = rounds(x, scale_);
    less += (less ^ both) & 1;
    const int atX = (both + less) / 2;
    const int atY = (both - less) / 2;
    Wave wave{kRipple[around(both >> 2, 16)], imageOf(all - both)};
    const bool other = (both >> 1 & 1) != 0;
    for (const Swell *swell : swells) {
        // (It goes neither up nor down to another water.)
        if (std::abs(all - both - swell->face) >= kBlockVoxels) continue;
        const double dx = atX + 0.5 - swell->x;
        const double dy = atY + 0.5 - swell->y;
        const double behind = swell->front - std::sqrt(dx * dx + dy * dy);
        if (behind < -1 || behind >= swell->stirs) continue;
        wave.aside += other ? kStir : -kStir;
        if (other || behind >= 1.5) continue;
        const int part = static_cast<int>((std::atan2(dy, dx) / std::numbers::pi + 1) / 2 * swell->parts);
        if (swell->gaps != 0 && part % swell->gaps == swell->gaps - 1) continue;
        wave.crest = std::max(wave.crest, static_cast<int>(256 * swell->crest * (dx * swell->toX + dy * swell->toY > 0 ? 1 : 0.5)));
    }
    wave.aside = std::clamp(wave.aside, -kAside, kAside);
    if (wave.crest > 0) {
        const int column = rounds(atX, kBlockVoxels);
        const int row = rounds(atY, kBlockVoxels);
        const auto water = waters_.find({column - around(column, kCellBlocks), row - around(row, kCellBlocks)});
        if (water != waters_.end() && water->second.shade != nullptr) wave.light = water->second.shade->light[place(around(row, kCellBlocks) * kCellBlocks + around(column, kCellBlocks))];
    }
    return wave;
}

// The place on the canvas of a patch, so many from the first that shows.
std::size_t Painter::patch(int column, int row) const { return place(around(firstY_ + row, patchesHigh_) * patchesWide_ + around(firstX_ + column, patchesWide_)); }

bool Painter::paint(const Scene &scene, int width, int height, int scale, long tick) {
    bool anew = scale != scale_ || scene.set != set_;
    // Where the picture begins, from the far corner of the level's first cell.
    int half = kCellVoxels * scale;
    int left = static_cast<int>(std::lround((scene.eyeX - scene.eyeY) * half)) - width / 2;
    int top = static_cast<int>(std::lround((scene.eyeX + scene.eyeY + 1) * half / 2)) - height / 2;
    bool moved = anew || width != width_ || height != height_ || left != left_ || top != top_;
    if (anew) {
        sprites_.clear();
        darks_.clear();
    }
    if (anew || scene.dark != dark_) patches_.clear();
    // What has not shown for long makes room.
    paints_++;
    auto forget = [&](auto &kept) {
        if (paints_ % (kLong / 4) == 0 && kept.size() > kMany) std::erase_if(kept, [&](const auto &one) { return one.second.shown + kLong < paints_; });
    };
    forget(sprites_);
    forget(darks_);
    scale_ = scale;
    set_ = scene.set;
    dark_ = scene.dark;
    std::vector<int> frames;
    frames.reserve(scene.things.size() + scene.rings.size());
    for (const Placed &thing : scene.things) {
        // A memory does not move.
        long at = thing.look == Look::kMemory ? 0 : thing.still >= 0 ? thing.still
                                                                     : tick - thing.late;
        frames.push_back(scene.models[static_cast<std::size_t>(thing.model)].frameAt(at));
    }
    for (const Ring &ring : scene.rings) frames.push_back(stepOf(ring, tick));
    bool changed = anew || scene.changes != changes_;
    if (!changed && !moved && frames == frames_ && scene.marks == marks_) return false;
    frames_ = std::move(frames);
    marks_ = scene.marks;
    // (A mark lies on the ground of its cell, and lower than any ground on a
    // pane of glass, which shows over a chasm or where nothing is known.)
    std::vector<Placed> panes;
    for (const Mark &one : marks_) panes.push_back({-1, one.x, one.y, -kBlockVoxels, 0, 0, Look::kMemory});
    std::vector<Standing> all;
    for (std::size_t i = 0; i < scene.things.size(); i++) all.push_back({&scene.things[i], frames_[i]});
    for (const Placed &pane : panes) all.push_back({&pane, 0});
    find(scene, all);
    if (changed || moved) {
        shade(scene, all);
        sink(scene, all);
    }
    cast(scene, all, all);
    changes_ = scene.changes;
    for (const Standing &one : all) farthest_ = std::min(farthest_, one.thing->x + one.thing->y);
    follow(width, height, left, top);

    // What shows in the picture, and the sum of it all in every patch.
    std::vector<Shown> shown;
    // (A place of the canvas shows something else once it is another patch of
    // the level's.)
    std::vector<std::uint64_t> sums(stale_.size());
    for (int row = 0; row < patchesHigh_; row++) {
        for (int column = 0; column < patchesWide_; column++) sums[patch(column, row)] = paired(firstX_ + column, firstY_ + row);
    }
    // (Where the middle of a thing is on the ground, from the level's corner; and
    // the patches that a box of pixels is on, from the first that shows.)
    auto spot = [&](const Placed &thing) {
        return std::pair{(thing.x - thing.y) * half + (thing.dx - thing.dy) * scale, (thing.x + thing.y) * half / 2 + ((thing.dx + thing.dy) * scale >> 1)};
    };
    auto eachPatch = [&](int from, int to, int top, int bottom, auto visit) {
        if (to < 0 || from >= wide_ || bottom < 0 || top >= high_) return;
        for (int row = std::max(0, top) / kPatch; row <= std::min(high_ - 1, bottom) / kPatch; row++) {
            for (int column = std::max(0, from) / kPatch; column <= std::min(wide_ - 1, to) / kPatch; column++) visit(patch(column, row));
        }
    };
    wet_.assign(sums.size(), 0);
    int under = 0;  // How far under water at the most is what it mirrors.
    auto show = [&](const Standing &one) {
        const Placed &thing = *one.thing;
        const Sprite &body = *one.sprite;
        if (body.dots.empty()) return;
        auto [fromX, fromY] = spot(thing);
        fromY -= one.foot() * scale;
        int x = fromX - firstX_ * kPatch;
        int y = fromY - firstY_ * kPatch;
        const Color *mark = nullptr;
        for (const Mark &one : marks_) {
            if (one.x == thing.x && one.y == thing.y) mark = &one.color;
        }
        const Shade *shade = thing.look == Look::kLit ? &shades_.at(block(thing)) : nullptr;
        auto water = waters_.find(block(thing));
        // (Two cells more, so that one beside its cell is still nearer than nothing.)
        std::int32_t near = ((2 + thing.x + thing.y - farthest_) * kCellVoxels + thing.dx + thing.dy + one.foot() + kUnder + thing.nearer()) * 4;
        std::uint64_t sum = mixed(mixed(0, paired(thing.model + 1, one.frame)), static_cast<std::uint32_t>(thing.turn * 4 + static_cast<int>(thing.look)));
        sum = mixed(sum, paired(fromX, fromY));
        sum = mixed(sum, paired(thing.z, one.mirrored ? 1 : 0));
        if (thing.stain >= 0) sum = mixed(sum, static_cast<std::uint64_t>(thing.stain) << 3 | static_cast<std::uint64_t>(thing.stainTurn));
        if (shade != nullptr) sum = mixed(sum, shade->sum);
        for (const Cast &cast : one.casts) sum = mixed(sum, cast.sum);
        if (water != waters_.end()) sum = mixed(sum, water->second.sum);
        if (thing.tint) sum = mixed(sum, 1U << 25 | static_cast<std::uint32_t>(thing.tint->r << 16 | thing.tint->g << 8 | thing.tint->b));
        if (mark != nullptr) sum = mixed(sum, 1U << 24 | static_cast<std::uint32_t>(mark->r << 16 | mark->g << 8 | mark->b));
        if (one.mirrored) {
            const int aside = kAside * scale;
            eachPatch(x + body.left - aside, x + body.right + aside, y + body.top - under * scale, y + body.bottom, [&](std::size_t at) {
                if (wet_[at] != 0) sums[at] = mixed(sums[at], sum);
            });
        } else {
            const int deep = body.clear < 0 || thing.z > -kUnder ? -1 : imageOf(body.clear + thing.z);
            under = std::max(under, deep);
            eachPatch(x + body.left, x + body.right, y + body.top, y + body.bottom, [&](std::size_t at) {
                sums[at] = mixed(sums[at], sum);
                wet_[at] = static_cast<std::uint8_t>(std::max<int>(wet_[at], deep + 1));
            });
        }
        shown.push_back({&thing, &body, &one.casts, shade, water == waters_.end() ? nullptr : &water->second, mark, x, y, near, one.mirrored});
    };
    for (const Standing &one : all) show(one);
    // Whatever stands up out of the ground is seen in the water too, as far under
    // it as it is high.
    std::vector<Standing> images;
    for (const Standing &one : all) {
        const Placed &thing = *one.thing;
        const int tall = thing.z + one.sprite->tall;
        if (thing.look == Look::kFelt || thing.model < 0 || tall < 3) continue;
        const auto [fromX, fromY] = spot(thing);
        const int x = fromX - firstX_ * kPatch;
        const int y = fromY - firstY_ * kPatch;
        const int wide = half + kAside * scale;
        bool wet = false;
        eachPatch(x - wide, x + wide, y - under * scale, y + half + tall * scale, [&](std::size_t at) { wet = wet || wet_[at] != 0; });
        if (wet) images.push_back({&thing, one.frame, true});
    }
    find(scene, images);
    cast(scene, all, images);
    for (const Standing &one : images) show(one);
    // And rings run over it.
    swells_ = swells(scene);
    for (int row = 0; row < patchesHigh_ && !swells_.empty(); row++) {
        for (int column = 0; column < patchesWide_; column++) {
            const std::size_t at = patch(column, row);
            for (const Swell &swell : swells_) {
                if (stirs(swell, column, row)) sums[at] = mixed(sums[at], swell.sum);
            }
        }
    }

    // Only the patches that are to show something else are painted again.
    for (std::size_t one = 0; one < sums.size(); one++) stale_[one] = patches_.empty() || sums[one] != patches_[one] ? 1 : 0;
    if (sums == patches_) return moved;
    patches_ = std::move(sums);
    crew_.share(patchesHigh_, [&](int row) { paintRow(row, shown); });
    return true;
}

// Paints those patches of a row, so many from the first that shows, that are to
// show something else.
void Painter::paintRow(int row, const std::vector<Shown> &shown) {
    // Where in `seen` each of its patches begins that is stale, one under the other.
    std::vector<int> begins(place(patchesWide_), -1);
    int high = 0;
    // What would be seen in it, were it all water, for each height that one has here:
    // of the columns that wet patches need, which is a little more than their own.
    const int aside = kAside * scale_;
    const int wide = wide_ + 2 * aside;
    const int lines = kPatch + kNear * scale_;
    int deepest = -1;
    std::vector<std::uint8_t> needed(place(wide), 0);
    for (int column = 0; column < patchesWide_; column++) {
        const std::size_t at = patch(column, row);
        if (stale_[at] == 0) continue;
        begins[place(column)] = high;
        high += kPatch;
        if (wet_[at] == 0) continue;
        std::fill_n(needed.begin() + column * kPatch, kPatch + 2 * aside, 1);
        deepest = std::max(deepest, wet_[at] - 1);
    }
    if (high == 0) return;
    std::vector<Seen> seen(place(high * kPatch));
    std::vector<Mirror> mirrors;
    for (int under : images_) {
        if (under <= deepest) mirrors.push_back({under, std::vector<Image>(place(wide * lines))});
    }
    // From the last to the first, which is mostly from near to far: a dot
    // behind another then costs no more than a look at it.
    for (std::size_t i = shown.size(); i-- > 0;) {
        const Shown &one = shown[i];
        if (!one.mirrored) {
            blit(one, row * kPatch, begins, seen);
            continue;
        }
        for (Mirror &mirror : mirrors) {
            const int from = row * kPatch + mirror.under * scale_;
            eachDot(one, from, from + lines, [&](const Dot &dot, int x, int y, std::int32_t depth) {
                // (Nothing is that is under the water.)
                if (x < -aside || x >= wide_ + aside || !needed[place(x + aside)] || through(dot.matter) || one.sprite->facets[dot.facet].high + one.thing->z < mirror.under / 2 - 1) return;
                Image &image = mirror.images[place(y * wide + x + aside)];
                if (depth > image.near) image = {depth, this->shown(dot, one)};
            });
        }
    }
    std::vector<const Swell *> near;
    for (int column = 0; column < patchesWide_; column++) {
        if (begins[place(column)] < 0) continue;
        near.clear();
        for (const Swell &swell : swells_) {
            if (stirs(swell, column, row)) near.push_back(&swell);
        }
        const std::size_t at = patch(column, row);
        const std::size_t across = at % place(patchesWide_);
        for (int i = 0; i < kPatch * kPatch; i++) {
            const Seen &one = seen[place(begins[place(column)] * kPatch + i)];
            std::uint32_t color = one.solid.color;
            if (one.water.near > one.solid.near) {
                // Its face mirrors what stands about, but what would be before it.
                Wave wave;
                Image image;
                if (((one.water.near - 1) & 3) == 0) {
                    wave = this->wave((firstX_ + column) * kPatch + i % kPatch, (firstY_ + row) * kPatch + i / kPatch, one.water.near, near);
                    const int own = ownOf(wave.under);
                    const auto mirror = std::find_if(mirrors.begin(), mirrors.end(), [&](const Mirror &that) { return that.under == own; });
                    if (mirror != mirrors.end()) image = mirror->images[place((i / kPatch + (wave.under - own) * scale_) * wide + column * kPatch + i % kPatch + aside + wave.aside * scale_)];
                    if (image.near + 4 * wave.under >= one.water.near) image = {};
                }
                color = drowned(one, wave, image);
            }
            // (What else is seen through shows in the face of water, but not under it.)
            if (one.veil.near > one.solid.near && one.veil.near >= one.water.near) color = laid(color, one.veil.color, kVeil);
            pixels_[(at - across) * kPatch * kPatch + place(i / kPatch * wide_) + across * kPatch + place(i % kPatch)] = color;
        }
    }
}

// The colour of water before what is behind it, with what its face mirrors.
std::uint32_t Painter::drowned(const Seen &one, const Wave &wave, const Image &image) const {
    // The more of it shows the deeper it is, and the more of its colour what is
    // behind it takes. (One voxel straight down is three on the way from the eye.)
    const std::uint32_t deep = static_cast<std::uint32_t>(one.water.near - one.solid.near) / 12;
    const std::uint32_t share = 256 * (deep + 5) / (deep + 11);
    std::uint32_t both = 0xff000000U;
    for (int c = 0, shift = 16; c < 3; c++, shift -= 8) {
        std::uint32_t a = ((one.solid.color >> shift) & 0xff) * (256 * 256 - share * (256 - kept(one.keeps, c))) >> 16;
        a = (a * (256 - share) + ((one.water.color >> shift) & 0xff) * share) >> 8;
        if (image.near != 0) a = (a * (256 - kMirror) + ((image.color >> shift) & 0xff) * kMirror) >> 8;
        if (wave.crest > 0) a = std::min(255U, a + (static_cast<std::uint32_t>(wave.crest) * (a * 6 + wave.light[place(c)] * 4U) >> 11));
        both |= a << shift;
    }
    return both;
}

}  // namespace lucerna
