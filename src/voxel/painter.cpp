#include "painter.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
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
// How much water keeps of red, green and blue, 256 for all of it, is one number:
// each of them so many bits of it.
constexpr int kKept = 10;
std::uint32_t kept(std::uint32_t keeps, int channel) { return keeps >> (2 - channel) * kKept & ((1U << kKept) - 1); }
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

// Where a number is of so many that go round, below 0 too.
int around(int number, int many) { return ((number % many) + many) % many; }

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
Painter::Sprite Painter::draw(const Model &model, int frame, int turn, const Model *stain, int stainTurn, bool stands) const {
    constexpr int kSide = kCellVoxels;
    auto spot = [](int x, int y, int z) { return place((z * kSide + y) * kSide + x); };
    // 0 for nothing, else the colour's number; and the voxels turned. Over
    // the highest there is one layer of air, if there is room.
    int tall = 1;
    for (const Voxel &voxel : model.voxels(frame)) tall = std::max(tall, std::min(voxel.z + 2, kMostHigh));
    std::vector<std::uint8_t> body(place(kSide * kSide * tall), 0);
    auto row = [](int y, int z) { return place(z * kSide + y); };
    Rows open(place(kSide * tall), ~0U);
    std::vector<Voxel> voxels;
    for (const Voxel &whole : model.voxels(frame)) {
        const Voxel voxel = turned(whole, turn);
        body[spot(voxel.x, voxel.y, voxel.z)] = voxel.color;
        if (!through(model.paint(voxel.color).matter)) open[row(voxel.y, voxel.z)] &= ~(1U << voxel.x);
        if (model.holds(whole)) voxels.push_back(voxel);
    }
    auto at = [&](int x, int y, int z) -> int {
        if (x < 0 || y < 0 || z < 0 || x >= kSide || y >= kSide || z >= tall) return 0;
        return body[spot(x, y, z)];
    };

    Sprite sprite;
    // What air reaches is outside; all else is solid, though a file holds
    // only the voxels that can be seen.
    const Rows air = aired(open);
    for (int i = 0; i < kFlat; i++) {
        const Voxel whole{static_cast<std::uint8_t>(i % kCellBlocks * kBlockVoxels), static_cast<std::uint8_t>(i / kCellBlocks * kBlockVoxels)};
        if (!model.holds(whole)) continue;
        const Voxel voxel = turned(whole, turn);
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
            drop = turned(drop, stainTurn);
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
    for (const Voxel &voxel : voxels) {
        std::uint8_t over = stained[spot(voxel.x, voxel.y, voxel.z)];
        const Paint &paint = over == 0 ? model.paint(voxel.color) : stain->paint(over);
        bool glass = through(paint.matter);
        int twice = (voxel.x + voxel.y) * scale_ - 2 * (voxel.z + 1) * scale_;
        int px = (voxel.x - voxel.y) * scale_;
        int py = (twice - (twice & 1)) / 2;
        for (int face = 0; face < 3; face++) {
            int beside = at(voxel.x + kToward[face][0], voxel.y + kToward[face][1], voxel.z + kToward[face][2]);
            // A solid's face shows through what is before it.
            if (beside != 0 && (glass || !through(model.paint(static_cast<std::uint8_t>(beside)).matter))) continue;
            auto depth = static_cast<std::uint16_t>((voxel.x + voxel.y + voxel.z) * 4 + face + 1);
            for (auto [dx, dy] : stamps[twice & 1].pixels[face]) {
                Dot &dot = nearest[glass ? 1 : 0][place((py + dy + above) * wide + px + dx + left)];
                if (dot.depth >= depth) continue;
                dot = {static_cast<std::int16_t>(px + dx), static_cast<std::int16_t>(py + dy), depth, paint.r, paint.g, paint.b, paint.matter,
                       static_cast<std::uint8_t>(voxel.y / kBlockVoxels * kCellBlocks + voxel.x / kBlockVoxels),
                       static_cast<std::int8_t>(voxel.z)};
            }
        }
    }
    if (stands) sprite.dots = raise(nearest[0], wide, left, above);
    auto around = static_cast<std::ptrdiff_t>(sprite.dots.size());
    for (std::size_t i = 0; i < nearest[0].size(); i++) {
        if (nearest[0][i].depth != 0) sprite.dots.push_back(nearest[0][i]);
        if (nearest[1][i].depth > nearest[0][i].depth) {
            sprite.dots.push_back(nearest[1][i]);
            sprite.clear |= nearest[1][i].matter == kGlass;
        }
    }
    std::inplace_merge(sprite.dots.begin(), sprite.dots.begin() + around, sprite.dots.end(), [](const Dot &one, const Dot &other) { return one.y < other.y; });
    for (const Dot &dot : sprite.dots) {
        sprite.left = std::min<int>(sprite.left, dot.x);
        sprite.right = std::max<int>(sprite.right, dot.x);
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

// All that stands in the scene, and the panes that marks lie on, with their
// sprites: those that are not there yet are drawn.
std::vector<Painter::Standing> Painter::standing(const Scene &scene, const std::vector<Placed> &panes) {
    std::vector<Standing> all;
    std::vector<Standing> fresh;
    auto add = [&](const Placed &thing, int frame) {
        // (A model has at most kMostFrames, 2^12, and there are fewer than 2^22.
        // All that reaches down to the depth of the ground is ground.)
        std::uint64_t key = static_cast<std::uint64_t>(thing.z > -kUnder) << 63 | static_cast<std::uint64_t>(thing.stain + 1) << 40 |
                            static_cast<std::uint64_t>(thing.model + 1) << 18 | static_cast<std::uint64_t>(frame << 6 | thing.stainTurn << 3 | thing.turn);
        auto [found, missing] = sprites_.try_emplace(key);
        found->second.shown = paints_;
        all.push_back({&thing, frame, &found->second});
        if (missing) fresh.push_back(all.back());
    };
    for (std::size_t i = 0; i < scene.things.size(); i++) add(scene.things[i], frames_[i]);
    for (const Placed &pane : panes) add(pane, 0);
    crew_.share(static_cast<int>(fresh.size()), [&](int i) {
        auto [thing, frame, sprite] = fresh[place(i)];
        const Model &model = thing->model < 0 ? pane_ : scene.models[place(thing->model)];
        const Model *stain = thing->stain < 0 ? nullptr : &scene.models[place(thing->stain)];
        *sprite = draw(model, frame, thing->turn, stain, thing->stainTurn, thing->z > -kUnder);
        sprite->shown = paints_;
    });
    return all;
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
    for (const auto &[placed, frame, body] : all) {
        const Placed &thing = *placed;
        auto [column, row] = block(thing);
        column -= left;
        row -= top;
        if (thing.look == Look::kFelt || column < 0 || row < 0 || column + kCellBlocks > wide || row + kCellBlocks > high) continue;
        int lift = (thing.z + kUnder) / kBlockVoxels;
        for (int layer = std::max(0, -lift); layer < kLayers && layer + lift < kLayers; layer++) {
            std::uint8_t *to = full.data() + flat * place(layer + lift) + place(row * wide + column);
            const std::uint8_t *from = body->solid.data() + layer * kFlat;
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

    for (auto &[first, shade] : shades_) {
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
        for (const auto &light : shade.light) shade.sum = mixed(shade.sum, (static_cast<std::uint64_t>(light[0]) << 32) | (static_cast<std::uint64_t>(light[1]) << 16) | light[2]);
        for (std::size_t i = 0; i < shade.open.size(); i += 8) {
            std::uint64_t eight = 0;
            std::memcpy(&eight, shade.open.data() + i, 8);
            shade.sum = mixed(shade.sum, eight);
        }
    }
}

// What the water lets through on the blocks of every cell that has some.
void Painter::sink(const Scene &scene, const std::vector<Standing> &all) {
    waters_.clear();
    for (const auto &[thing, frame, sprite] : all) {
        if (!sprite->clear || thing->z > -kUnder) continue;
        auto [water, missing] = waters_.try_emplace(block(*thing));
        for (int spot = 0; missing && spot < kFlat; spot++) {
            std::uint32_t &keeps = water->second.keeps[place(spot)];
            keeps = 1;  // (So that it is never 0.)
            for (double part : between(scene.water, water->first, spot)) keeps = keeps << kKept | static_cast<std::uint32_t>(std::lround(part * 256));
            water->second.sum = mixed(water->second.sum, keeps);
        }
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
    int face = (dot.depth - 1) & 3;
    int layer = std::clamp((dot.high + thing.z + kUnder) / kBlockVoxels, 0, kLayers - 1);
    int own[3] = {dot.r, dot.g, dot.b};
    if (isWater(dot, thing)) {
        for (int c = 0; c < 3; c++) own[c] = own[c] * kept(one.water->keeps[dot.spot], c) >> 8;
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
    const int past = thing.look == Look::kMemory ? 256 : shade != nullptr && thing.z <= -kUnder ? shade->past[dot.spot]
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
            const std::array<std::uint16_t, 3> &light = shade->light[dot.spot];
            int lr = light[0];
            int lg = light[1];
            int lb = light[2];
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
            strength = strength * (shade->open[place(layer * kFlat + dot.spot)] + 1) / 100;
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

// Draws the lines of a thing, from one to before another, over what is there,
// where they are nearer: on the patches of a row that are `stale`, which begins
// at `canvas`.
void Painter::blit(const Shown &one, int from, int to, const std::uint8_t *stale, std::size_t canvas) {
    const Placed &thing = *one.thing;
    const Sprite &sprite = *one.sprite;
    // (Two cells more, so that one beside its cell is still nearer than nothing.)
    std::int32_t base = ((2 + thing.x + thing.y - farthest_) * kCellVoxels + thing.dx + thing.dy + thing.z + kUnder) * 4;
    int fromX = around(firstX_, patchesWide_) * kPatch;
    for (int y = std::max(from, one.top + sprite.top); y < std::min(to, one.top + sprite.bottom + 1); y++) {
        const int *line = &sprite.lines[place(y - one.top - sprite.top)];
        for (int i = line[0]; i < line[1]; i++) {
            const Dot &dot = sprite.dots[place(i)];
            int x = one.left + dot.x;
            if (x < 0 || x >= wide_) continue;
            x += x + fromX < wide_ ? fromX : fromX - wide_;
            if (!stale[x / kPatch]) continue;
            std::size_t at = canvas + place((y - from) * wide_ + x);
            std::int32_t depth = base + dot.depth;
            bool through = thing.look == Look::kFelt || (dot.matter & (kGlass | kCloud | kAround)) != 0;
            std::int32_t &nearest = through ? veil_[at] : depth_[at];
            // (Of two as near, the one placed later, so drawn before, lies over
            // the other.)
            if (depth <= nearest) continue;
            nearest = depth;
            (through ? film_ : pixels_)[at] = shown(dot, one);
            if (through) keeps_[at] = isWater(dot, thing) ? one.water->keeps[dot.spot] : 0;
        }
    }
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
    depth_.assign(all, 0);
    veil_.assign(all, 0);
    film_.assign(all, 0);
    keeps_.assign(all, 0);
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
    if (anew) sprites_.clear();
    if (anew || scene.dark != dark_) patches_.clear();
    // What has not shown for long makes room.
    paints_++;
    if (sprites_.size() > kMany) std::erase_if(sprites_, [&](const auto &one) { return one.second.shown + kLong < paints_; });
    scale_ = scale;
    set_ = scene.set;
    dark_ = scene.dark;
    std::vector<int> frames;
    frames.reserve(scene.things.size());
    for (const Placed &thing : scene.things) {
        // A memory does not move.
        long at = thing.look == Look::kMemory ? 0 : thing.still >= 0 ? thing.still
                                                                     : tick - thing.late;
        frames.push_back(scene.models[static_cast<std::size_t>(thing.model)].frameAt(at));
    }
    bool changed = anew || scene.changes != changes_;
    if (!changed && !moved && frames == frames_ && scene.marks == marks_) return false;
    frames_ = std::move(frames);
    marks_ = scene.marks;
    // (A mark lies on the ground of its cell, and lower than any ground on a
    // pane of glass, which shows over a chasm or where nothing is known.)
    std::vector<Placed> panes;
    for (const Mark &one : marks_) panes.push_back({-1, one.x, one.y, -kBlockVoxels, 0, 0, Look::kMemory});
    const std::vector<Standing> all = standing(scene, panes);
    if (changed || moved) {
        shade(scene, all);
        sink(scene, all);
    }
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
    for (const auto &[placed, frame, sprite] : all) {
        const Placed &thing = *placed;
        const Sprite &body = *sprite;
        // From the level's corner, and from the first patch that shows.
        int fromX = (thing.x - thing.y) * half + (thing.dx - thing.dy) * scale;
        int fromY = (thing.x + thing.y) * half / 2 + ((thing.dx + thing.dy) * scale >> 1) - thing.z * scale;
        int x = fromX - firstX_ * kPatch;
        int y = fromY - firstY_ * kPatch;
        if (body.dots.empty() || x + body.right < 0 || x + body.left >= wide_ || y + body.bottom < 0 || y + body.top >= high_) continue;
        const Color *mark = nullptr;
        for (const Mark &one : marks_) {
            if (one.x == thing.x && one.y == thing.y) mark = &one.color;
        }
        const Shade *shade = thing.look == Look::kLit ? &shades_.at(block(thing)) : nullptr;
        auto water = waters_.find(block(thing));
        shown.push_back({&thing, &body, shade, water == waters_.end() ? nullptr : &water->second, mark, x, y});
        std::uint64_t sum = mixed(mixed(0, paired(thing.model + 1, frame)), static_cast<std::uint32_t>(thing.turn * 4 + static_cast<int>(thing.look)));
        sum = mixed(sum, paired(fromX, fromY));
        sum = mixed(sum, static_cast<std::uint32_t>(thing.z));
        if (thing.stain >= 0) sum = mixed(sum, static_cast<std::uint64_t>(thing.stain) << 3 | static_cast<std::uint64_t>(thing.stainTurn));
        if (shade != nullptr) sum = mixed(sum, shade->sum);
        if (water != waters_.end()) sum = mixed(sum, water->second.sum);
        if (thing.tint) sum = mixed(sum, 1U << 25 | static_cast<std::uint32_t>(thing.tint->r << 16 | thing.tint->g << 8 | thing.tint->b));
        if (mark != nullptr) sum = mixed(sum, 1U << 24 | static_cast<std::uint32_t>(mark->r << 16 | mark->g << 8 | mark->b));
        for (int row = std::max(0, y + body.top) / kPatch; row <= std::min(high_ - 1, y + body.bottom) / kPatch; row++) {
            for (int column = std::max(0, x + body.left) / kPatch; column <= std::min(wide_ - 1, x + body.right) / kPatch; column++) {
                std::uint64_t &at = sums[patch(column, row)];
                at = mixed(at, sum);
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
    std::size_t first = place(around(firstY_ + row, patchesHigh_) * patchesWide_);
    const std::uint8_t *stale = &stale_[first];
    std::size_t canvas = first * kPatch * kPatch;
    // The lines of its stale patches, each given to `visit`.
    auto eachLine = [&](auto visit) {
        for (std::size_t column = 0; column < place(patchesWide_); column++) {
            for (std::size_t y = 0; stale[column] != 0 && y < place(kPatch); y++) visit(static_cast<std::ptrdiff_t>(canvas + y * place(wide_) + column * kPatch));
        }
    };
    if (std::none_of(stale, stale + patchesWide_, [](std::uint8_t one) { return one != 0; })) return;
    eachLine([&](std::ptrdiff_t at) {
        std::fill_n(pixels_.begin() + at, kPatch, 0);
        std::fill_n(depth_.begin() + at, kPatch, 0);
        std::fill_n(veil_.begin() + at, kPatch, 0);
    });
    // From the last to the first, which is mostly from near to far: a dot
    // behind another then costs no more than a look at it.
    for (std::size_t i = shown.size(); i-- > 0;) blit(shown[i], row * kPatch, (row + 1) * kPatch, stale, canvas);
    eachLine([&](std::ptrdiff_t at) { veil(static_cast<std::size_t>(at), kPatch); });
}

// Lays what is seen through over what is behind it.
void Painter::veil(std::size_t at, std::size_t wide) {
    for (std::size_t i = at; i < at + wide; i++) {
        if (veil_[i] <= depth_[i]) continue;
        std::uint32_t behind = pixels_[i];
        std::uint32_t over = film_[i];
        std::uint32_t both = 0xff000000U;
        // Of water the more shows the deeper it is, and the more of its colour
        // what is behind it takes. (One voxel straight down is three on the way
        // from the eye.)
        std::uint32_t deep = static_cast<std::uint32_t>(veil_[i] - depth_[i]) / 12;
        std::uint32_t share = keeps_[i] == 0 ? kVeil : 256 * (deep + 5) / (deep + 11);
        for (int c = 0, shift = 16; c < 3; c++, shift -= 8) {
            std::uint32_t a = (behind >> shift) & 0xff;
            if (keeps_[i] != 0) a = a * (256 * 256 - share * (256 - kept(keeps_[i], c))) >> 16;
            std::uint32_t b = (over >> shift) & 0xff;
            both |= ((a * (256 - share) + b * share) >> 8) << shift;
        }
        pixels_[i] = both;
    }
}

}  // namespace lucerna
