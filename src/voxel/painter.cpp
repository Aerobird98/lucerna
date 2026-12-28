#include "painter.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "parts.hpp"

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
// How many sprites are kept whatever they are, and for how many paintings
// one that does not show is, when there are more.
constexpr std::size_t kMany = 800;
constexpr std::uint64_t kLong = 200;

// A colour with so much of another, of 256, over it.
std::uint32_t laid(std::uint32_t behind, std::uint32_t over, std::uint32_t share) {
    std::uint32_t both = 0xff000000U;
    for (int shift = 0; shift < 24; shift += 8) both |= (((behind >> shift) & 0xff) * (256 - share) + ((over >> shift) & 0xff) * share) >> 8 << shift;
    return both;
}

}  // namespace

// How much of the light on its block gets to a dot, of 256: that of every lamp, if
// nothing stands before its voxel.
int Painter::falls(const Dot &dot, const Facet &facet, const Shown &one) const {
    // (Into the ground light comes from right over it. All faces of a voxel on a rim
    // are as bright.)
    std::size_t face = (dot.matter & kRim) != 0 ? 3 : (dot.depth - 1) & 3;
    if (facet.high + one.thing->z < 0) face = 0;
    // (And whoever stands on a cell is lit as its middle is.)
    const std::size_t spot = place(one.thing->z > -kUnder ? kFlat / 2 + kCellBlocks / 2 : facet.spot());
    int falls = one.shade->falls[face][spot];
    for (const Cast &cast : *one.casts) {
        if ((*cast.facets)[dot.facet]) falls -= cast.beam->falls[face][spot];
    }
    return falls;
}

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

}  // namespace lucerna
