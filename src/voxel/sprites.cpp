#include <algorithm>
#include <bit>
#include <cmath>
#include <utility>

#include "parts.hpp"

namespace lucerna {

namespace {

// How high above a model's foot what stains it can land.
constexpr int kSpill = kCellVoxels;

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

}  // namespace lucerna
