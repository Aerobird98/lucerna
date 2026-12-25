#include "painter.hpp"

#include <algorithm>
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

// A voxel of a cell turned by so many quarters, from x to y; from 4 on it is
// its mirror image that is turned, by 4 quarters less.
Voxel turned(Voxel voxel, int turn) {
    if (turn >= 4) std::swap(voxel.x, voxel.y);
    for (int i = turn % 4; i > 0; i--) voxel = {static_cast<std::uint8_t>(kCellVoxels - 1 - voxel.y), voxel.x, voxel.z, voxel.color};
    return voxel;
}

int brightness(int r, int g, int b) { return (r * 77 + g * 151 + b * 28) >> 8; }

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
    std::vector<Voxel> voxels = model.voxels(frame);
    int tall = 1;
    for (const Voxel &voxel : voxels) tall = std::max(tall, std::min(voxel.z + 2, kMostHigh));
    std::vector<std::uint8_t> body(place(kSide * kSide * tall), 0);
    for (Voxel &voxel : voxels) {
        voxel = turned(voxel, turn);
        body[spot(voxel.x, voxel.y, voxel.z)] = voxel.color;
    }
    auto at = [&](int x, int y, int z) -> int {
        if (x < 0 || y < 0 || z < 0 || x >= kSide || y >= kSide || z >= tall) return 0;
        return body[spot(x, y, z)];
    };

    Sprite sprite;
    // What air can reach from the sides and from above is outside; all else
    // is solid, though a file holds only the voxels that can be seen.
    std::vector<bool> air(body.size(), false);
    std::vector<std::array<int, 3>> open;
    auto visit = [&](int x, int y, int z) {
        if (x < 0 || y < 0 || z < 0 || x >= kSide || y >= kSide || z >= tall || air[spot(x, y, z)]) return;
        int color = at(x, y, z);
        if (color != 0 && (model.paint(static_cast<std::uint8_t>(color)).matter & (kGlass | kCloud)) == 0) return;
        air[spot(x, y, z)] = true;
        open.push_back({x, y, z});
    };
    for (int z = 0; z < tall; z++) {
        for (int i = 0; i < kSide; i++) {
            visit(i, 0, z);
            visit(i, kSide - 1, z);
            visit(0, i, z);
            visit(kSide - 1, i, z);
        }
    }
    while (!open.empty()) {
        auto [x, y, z] = open.back();
        open.pop_back();
        visit(x + 1, y, z);
        visit(x - 1, y, z);
        visit(x, y + 1, z);
        visit(x, y - 1, z);
        visit(x, y, z + 1);
        visit(x, y, z - 1);
    }
    for (int z = 0; z < tall; z++) {
        for (int y = 0; y < kSide; y++) {
            for (int x = 0; x < kSide; x++) {
                if (air[spot(x, y, z)]) continue;
                sprite.solid[place((z / kBlockVoxels * kCellBlocks + y / kBlockVoxels) * kCellBlocks + x / kBlockVoxels)]++;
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
                std::size_t here = spot(drop.x, drop.y, z);
                if (air[here] || !air[spot(drop.x, drop.y, z + 1)]) continue;
                stained[here] = drop.color;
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
        bool through = (paint.matter & (kGlass | kCloud)) != 0;
        int twice = (voxel.x + voxel.y) * scale_ - 2 * (voxel.z + 1) * scale_;
        int px = (voxel.x - voxel.y) * scale_;
        int py = (twice - (twice & 1)) / 2;
        for (int face = 0; face < 3; face++) {
            int beside = at(voxel.x + kToward[face][0], voxel.y + kToward[face][1], voxel.z + kToward[face][2]);
            // A solid's face shows through what is before it.
            if (beside != 0 && (through || (model.paint(static_cast<std::uint8_t>(beside)).matter & (kGlass | kCloud)) == 0)) continue;
            auto depth = static_cast<std::uint16_t>((voxel.x + voxel.y + voxel.z) * 4 + face + 1);
            for (auto [dx, dy] : stamps[twice & 1].pixels[face]) {
                Dot &dot = nearest[through ? 1 : 0][place((py + dy + above) * wide + px + dx + left)];
                if (dot.depth >= depth) continue;
                dot = {static_cast<std::int16_t>(px + dx), static_cast<std::int16_t>(py + dy), depth, paint.r, paint.g, paint.b, paint.matter,
                       static_cast<std::uint8_t>(voxel.y / kBlockVoxels * kCellBlocks + voxel.x / kBlockVoxels),
                       static_cast<std::int8_t>(voxel.z / kBlockVoxels)};
            }
        }
    }
    if (stands) sprite.dots = raise(nearest[0], wide, left, above);
    for (std::size_t i = 0; i < nearest[0].size(); i++) {
        if (nearest[0][i].depth != 0) sprite.dots.push_back(nearest[0][i]);
        if (nearest[1][i].depth > nearest[0][i].depth) sprite.dots.push_back(nearest[1][i]);
    }
    for (const Dot &dot : sprite.dots) {
        sprite.left = std::min<int>(sprite.left, dot.x);
        sprite.top = std::min<int>(sprite.top, dot.y);
        sprite.right = std::max<int>(sprite.right, dot.x);
        sprite.bottom = std::max<int>(sprite.bottom, dot.y);
    }
    return sprite;
}

const Painter::Sprite &Painter::sprite(const Scene &scene, const Placed &thing, int frame) {
    const Model &model = thing.model < 0 ? pane_ : scene.models[place(thing.model)];
    const Model *stain = thing.stain < 0 ? nullptr : &scene.models[place(thing.stain)];
    // (All that reaches down to the depth of the ground is ground.)
    bool stands = thing.z > -kUnder;
    // (A model has at most kMostFrames, 2^12, and there are fewer than 2^22.)
    std::uint64_t key = static_cast<std::uint64_t>(stands) << 63 | static_cast<std::uint64_t>(thing.stain + 1) << 40 | static_cast<std::uint64_t>(thing.model + 1) << 18 | static_cast<std::uint64_t>(frame << 6 | thing.stainTurn << 3 | thing.turn);
    auto found = sprites_.find(key);
    if (found == sprites_.end()) found = sprites_.emplace(key, draw(model, frame, thing.turn, stain, thing.stainTurn, stands)).first;
    found->second.shown = paints_;
    return found->second;
}

std::pair<int, int> Painter::block(const Placed &thing) {
    auto nearest = [](int cell, int beside) { return (cell - 1) * kCellBlocks + (kCellVoxels + beside + kBlockVoxels / 2) / kBlockVoxels; };
    return {nearest(thing.x, thing.dx), nearest(thing.y, thing.dy)};
}

// The light on every block that something lit in the picture stands on: the
// level's, one of a cell, runs from the middle of one to the next in steps;
// and less of it comes down where something stands about.
void Painter::shade(const Scene &scene) {
    shades_.clear();
    for (const Placed &thing : scene.things) {
        if (thing.look == Look::kLit && scene.reaches(thing.x, thing.y)) shades_[block(thing)];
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
    for (std::size_t i = 0; i < scene.things.size(); i++) {
        const Placed &thing = scene.things[i];
        auto [column, row] = block(thing);
        column -= left;
        row -= top;
        if (thing.look == Look::kFelt || column < 0 || row < 0 || column + kCellBlocks > wide || row + kCellBlocks > high) continue;
        const Sprite &body = sprite(scene, thing, frames_[i]);
        int lift = (thing.z + kUnder) / kBlockVoxels;
        for (int layer = std::max(0, -lift); layer < kLayers && layer + lift < kLayers; layer++) {
            std::uint8_t *to = full.data() + flat * place(layer + lift) + place(row * wide + column);
            const std::uint8_t *from = body.solid.data() + layer * kFlat;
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

    auto lit = [&](int x, int y) -> const std::array<float, 3> * {
        if (scene.light.empty() || x < scene.lightX || y < scene.lightY || x >= scene.lightX + scene.lightWidth || y >= scene.lightY + scene.lightHeight) return nullptr;
        return &scene.light[place((y - scene.lightY) * scene.lightWidth + x - scene.lightX)];
    };
    for (auto &[first, shade] : shades_) {
        for (int spot = 0; spot < kFlat; spot++) {
            // Between the middles of the four cells around the block.
            int across = first.first + spot % kCellBlocks;
            int down = first.second + spot / kCellBlocks;
            double x = (across + 0.5) / kCellBlocks - 0.5;
            double y = (down + 0.5) / kCellBlocks - 0.5;
            int x0 = static_cast<int>(std::floor(x));
            int y0 = static_cast<int>(std::floor(y));
            double sum[3] = {0, 0, 0};
            double weight = 0;
            for (int k = 0; k < 4; k++) {
                const std::array<float, 3> *light = lit(x0 + (k & 1), y0 + (k >> 1));
                if (light == nullptr) continue;
                double part = ((k & 1) ? x - x0 : 1 - (x - x0)) * ((k >> 1) ? y - y0 : 1 - (y - y0));
                for (int c = 0; c < 3; c++) sum[c] += (*light)[static_cast<std::size_t>(c)] * part;
                weight += part;
            }
            double most = 0;
            for (double &value : sum) {
                value = weight > 0 ? value / weight : scene.light.empty() ? 1
                                                                          : 0;
                most = std::max(most, value);
            }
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

// The colour a dot of a thing shows in: by how the thing looks, what it is
// made of there, and the light on it.
std::uint32_t Painter::shown(const Dot &dot, const Placed &thing, const Shade *shade, const Color *mark) {
    if (dot.matter == kAround) return kDark;
    int face = (dot.depth - 1) & 3;
    int r, g, b;
    // As it would be with its colours in the light, or without.
    auto toned = [&](int red, int green, int blue, const int(&faces)[3]) {
        r = red * faces[face] / 100;
        g = green * faces[face] / 100;
        b = blue * faces[face] / 100;
    };
    int bright = brightness(dot.r, dot.g, dot.b);
    if (thing.look == Look::kFelt) {
        r = std::min(255, (60 + bright) * 170 / 128);
        g = std::min(255, (60 + bright) * 96 / 128);
        b = std::min(255, (60 + bright) * 190 / 128);
    } else if (thing.look == Look::kMemory) {
        // Cold and dim, and what is near alike is as bright. A third of its
        // own hue is left, so that grass, water and stone are told apart.
        int step = std::min(bright, 200) / 16 * 16 * 3 / 4 + std::min(bright, 200) / 4;
        auto hue = [&](int own) { return (own - bright) / 3; };
        toned(std::max(0, 9 + step * 98 / 256 + hue(dot.r)), std::max(0, 10 + step * 104 / 256 + hue(dot.g)),
              std::max(0, 16 + step * 128 / 256 + hue(dot.b)), kFaces);
    } else if (thing.look == Look::kStruck) {
        // Its forms are still told apart, its colours are not.
        int pale = 150 + bright / 3;
        toned(std::min(255, pale * 5 / 4), std::min(255, pale), pale * 4 / 5, kSoftFaces);
    } else {
        int own[3] = {dot.r, dot.g, dot.b};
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
            int layer = std::clamp(dot.layer + (thing.z + kUnder) / kBlockVoxels, 0, kLayers - 1);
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

// Draws the dots of a thing over what is there, where they are nearer.
void Painter::blit(const Sprite &sprite, const Placed &thing, const Shade *shade, const Color *mark, int left, int top) {
    // (Two cells more, so that one beside its cell is still nearer than nothing.)
    std::int32_t base = ((2 + thing.x + thing.y - farthest_) * kCellVoxels + thing.dx + thing.dy + thing.z + kUnder) * 4;
    for (const Dot &dot : sprite.dots) {
        int x = left + dot.x;
        int y = top + dot.y;
        if (x < 0 || y < 0 || x >= wide_ || y >= high_) continue;
        if (!stale_[place(y / kPatch * patchesWide_ + x / kPatch)]) continue;
        std::size_t at = static_cast<std::size_t>(y) * wide_ + x;
        std::int32_t depth = base + dot.depth;
        bool through = thing.look == Look::kFelt || (dot.matter & (kGlass | kCloud | kAround)) != 0;
        std::int32_t &nearest = through ? veil_[at] : depth_[at];
        // (Of two as near, the one placed later, so drawn before, lies over
        // the other.)
        if (depth <= nearest) continue;
        nearest = depth;
        (through ? film_ : pixels_)[at] = shown(dot, thing, shade, mark);
    }
}

// The rows of pixels of a patch: where each begins, and how wide it is.
template <typename Visit>
void Painter::eachRow(std::size_t patch, Visit visit) const {
    int left = static_cast<int>(patch) % patchesWide_ * kPatch;
    int top = static_cast<int>(patch) / patchesWide_ * kPatch;
    for (int y = top; y < top + kPatch; y++) visit(static_cast<std::size_t>(y) * wide_ + left, std::size_t{kPatch});
}

std::vector<std::uint32_t> Picture::pixels() const {
    std::vector<std::uint32_t> all;
    all.reserve(static_cast<std::size_t>(width) * height);
    for (int y = 0; y < height; y++) all.insert(all.end(), first + static_cast<std::ptrdiff_t>(y) * stride, first + static_cast<std::ptrdiff_t>(y) * stride + width);
    return all;
}

Picture Painter::picture() const {
    std::size_t first = static_cast<std::size_t>(top_ - firstY_ * kPatch) * wide_ + place(left_ - firstX_ * kPatch);
    return {width_, height_, wide_, pixels_.data() + first};
}

// The picture is so wide and high and begins at `left`, `top` from the
// level's corner: the patches that are in it still move along the canvas, and
// the others are to be painted.
void Painter::follow(int width, int height, int left, int top) {
    auto patch = [](int at) { return (at - ((at % kPatch) + kPatch) % kPatch) / kPatch; };
    int firstX = patch(left);
    int firstY = patch(top);
    // (One more than fits, and one for where the first begins before it.)
    int patchesWide = width / kPatch + 2;
    int patchesHigh = height / kPatch + 2;
    left_ = left;
    top_ = top;
    width_ = width;
    height_ = height;
    int wide = patchesWide * kPatch;
    int high = patchesHigh * kPatch;
    if (wide == wide_ && high == high_ && firstX == firstX_ && firstY == firstY_) return;
    std::vector<std::uint32_t> pixels(static_cast<std::size_t>(wide) * high, 0);
    std::vector<std::uint64_t> patches(place(patchesWide * patchesHigh), 0);
    int from = std::max(firstX, firstX_);
    int to = std::min(firstX + patchesWide, firstX_ + patchesWide_);
    for (int row = std::max(firstY, firstY_); from < to && row < std::min(firstY + patchesHigh, firstY_ + high_ / kPatch); row++) {
        std::copy_n(patches_.begin() + ((row - firstY_) * patchesWide_ + from - firstX_), to - from, patches.begin() + ((row - firstY) * patchesWide + from - firstX));
        for (int y = 0; y < kPatch; y++) {
            std::copy_n(pixels_.begin() + static_cast<std::ptrdiff_t>((row - firstY_) * kPatch + y) * wide_ + (from - firstX_) * kPatch, (to - from) * kPatch,
                        pixels.begin() + static_cast<std::ptrdiff_t>((row - firstY) * kPatch + y) * wide + (from - firstX) * kPatch);
        }
    }
    pixels_ = std::move(pixels);
    patches_ = std::move(patches);
    patchesWide_ = patchesWide;
    firstX_ = firstX;
    firstY_ = firstY;
    wide_ = wide;
    high_ = high;
    depth_.resize(pixels_.size());
    veil_.resize(pixels_.size());
    film_.resize(pixels_.size());
}

bool Painter::paint(const Scene &scene, int width, int height, int scale, long tick) {
    bool anew = scale != scale_ || scene.set != set_;
    // Where the picture begins, from the far corner of the level's first cell.
    int half = kCellVoxels * scale;
    int left = static_cast<int>(std::lround((scene.eyeX - scene.eyeY) * half)) - width / 2;
    int top = static_cast<int>(std::lround((scene.eyeX + scene.eyeY + 1) * half / 2)) - height / 2;
    bool moved = anew || width != width_ || height != height_ || left != left_ || top != top_;
    if (anew) {
        sprites_.clear();
        std::fill(patches_.begin(), patches_.end(), 0);
    }
    // What has not shown for long makes room.
    paints_++;
    if (sprites_.size() > kMany) std::erase_if(sprites_, [&](const auto &one) { return one.second.shown + kLong < paints_; });
    scale_ = scale;
    set_ = scene.set;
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
    if (changed || moved) shade(scene);
    changes_ = scene.changes;
    // (A mark lies on the ground of its cell, and lower than any ground on a
    // pane of glass, which shows over a chasm or where nothing is known.)
    std::vector<Placed> panes;
    for (const Mark &one : marks_) panes.push_back({-1, one.x, one.y, -kBlockVoxels, 0, 0, Look::kMemory});
    for (const Placed &thing : scene.things) farthest_ = std::min(farthest_, thing.x + thing.y);
    for (const Placed &pane : panes) farthest_ = std::min(farthest_, pane.x + pane.y);
    follow(width, height, left, top);

    // What shows in the picture, and the sum of it all in every patch.
    struct Shown {
        const Placed *thing;
        const Sprite *sprite;
        const Shade *shade;
        const Color *mark;
        int left, top;
    };
    std::vector<Shown> shown;
    std::vector<std::uint64_t> sums(patches_.size(), 1);
    // The patches a thing is on, each given to `visit` until that is true.
    auto anyPatch = [&](const Shown &one, auto visit) {
        int right = std::min(wide_ - 1, one.left + one.sprite->right) / kPatch;
        int bottom = std::min(high_ - 1, one.top + one.sprite->bottom) / kPatch;
        for (int row = std::max(0, one.top + one.sprite->top) / kPatch; row <= bottom; row++) {
            for (int column = std::max(0, one.left + one.sprite->left) / kPatch; column <= right; column++) {
                if (visit(place(row * patchesWide_ + column))) return true;
            }
        }
        return false;
    };
    auto take = [&](const Placed &thing, int frame) {
        if (!scene.reaches(thing.x, thing.y)) return;
        // From the level's corner, and on the canvas.
        int fromX = (thing.x - thing.y) * half + (thing.dx - thing.dy) * scale;
        int fromY = (thing.x + thing.y) * half / 2 + ((thing.dx + thing.dy) * scale >> 1) - thing.z * scale;
        int x = fromX - firstX_ * kPatch;
        int y = fromY - firstY_ * kPatch;
        const Sprite &body = sprite(scene, thing, frame);
        if (body.dots.empty() || x + body.right < 0 || x + body.left >= wide_ || y + body.bottom < 0 || y + body.top >= high_) return;
        const Color *mark = nullptr;
        for (const Mark &one : marks_) {
            if (one.x == thing.x && one.y == thing.y) mark = &one.color;
        }
        const Shade *shade = thing.look == Look::kLit ? &shades_.at(block(thing)) : nullptr;
        shown.push_back({&thing, &body, shade, mark, x, y});
        std::uint64_t sum = mixed(static_cast<std::uint64_t>(thing.model + 1) << 32 | static_cast<std::uint32_t>(frame), static_cast<std::uint32_t>(thing.turn * 4 + static_cast<int>(thing.look)));
        sum = mixed(sum, static_cast<std::uint64_t>(static_cast<std::uint32_t>(fromX)) << 32 | static_cast<std::uint32_t>(fromY));
        sum = mixed(sum, static_cast<std::uint32_t>(thing.z));
        if (thing.stain >= 0) sum = mixed(sum, static_cast<std::uint64_t>(thing.stain) << 3 | static_cast<std::uint64_t>(thing.stainTurn));
        if (shade != nullptr) sum = mixed(sum, shade->sum);
        if (thing.tint) sum = mixed(sum, 1U << 25 | static_cast<std::uint32_t>(thing.tint->r << 16 | thing.tint->g << 8 | thing.tint->b));
        if (mark != nullptr) sum = mixed(sum, 1U << 24 | static_cast<std::uint32_t>(mark->r << 16 | mark->g << 8 | mark->b));
        anyPatch(shown.back(), [&](std::size_t patch) {
            sums[patch] = mixed(sums[patch], sum);
            return false;
        });
    };
    for (std::size_t i = 0; i < scene.things.size(); i++) take(scene.things[i], frames_[i]);
    for (const Placed &pane : panes) take(pane, 0);

    // Only the patches that are to show something else are painted again.
    stale_.assign(patches_.size(), 0);
    bool any = false;
    for (std::size_t patch = 0; patch < sums.size(); patch++) {
        if (sums[patch] == patches_[patch]) continue;
        any = true;
        stale_[patch] = 1;
        eachRow(patch, [&](std::size_t at, std::size_t wide) {
            std::fill_n(pixels_.begin() + static_cast<std::ptrdiff_t>(at), wide, 0);
            std::fill_n(depth_.begin() + static_cast<std::ptrdiff_t>(at), wide, 0);
            std::fill_n(veil_.begin() + static_cast<std::ptrdiff_t>(at), wide, 0);
        });
    }
    if (!any) return moved;
    patches_ = std::move(sums);
    // From the last to the first, which is mostly from near to far: a dot
    // behind another then costs no more than a look at it.
    for (std::size_t i = shown.size(); i-- > 0;) {
        const Shown &one = shown[i];
        if (!anyPatch(one, [&](std::size_t patch) { return stale_[patch] != 0; })) continue;
        blit(*one.sprite, *one.thing, one.shade, one.mark, one.left, one.top);
    }
    for (std::size_t patch = 0; patch < stale_.size(); patch++) {
        if (stale_[patch] != 0) eachRow(patch, [&](std::size_t at, std::size_t wide) { veil(at, wide); });
    }
    return true;
}

// Lays what is seen through over what is behind it.
void Painter::veil(std::size_t at, std::size_t wide) {
    for (std::size_t i = at; i < at + wide; i++) {
        if (veil_[i] <= depth_[i]) continue;
        std::uint32_t behind = pixels_[i];
        std::uint32_t over = film_[i];
        std::uint32_t both = 0xff000000U;
        for (int shift = 0; shift < 24; shift += 8) {
            std::uint32_t a = (behind >> shift) & 0xff;
            std::uint32_t b = (over >> shift) & 0xff;
            both |= ((a * (256 - kVeil) + b * kVeil) >> 8) << shift;
        }
        pixels_[i] = both;
    }
}

}  // namespace lucerna
