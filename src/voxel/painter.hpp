// Paints a scene of voxels (scene.hpp) as pixels, on the processor: every
// voxel in whole pixels, strictly on its grid, and the same on every system.
//
// A model seen from one side, turned one way, is always the same dots: they
// are worked out once and kept while they show (the Flyweight pattern), each knowing its
// depth and its voxel, which the light falls on. And only the
// patches of the picture that show something else than before are painted: they
// lie fast on the level, so that when the eye moves only its edge is painted.
#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../core/crew.hpp"
#include "rays.hpp"
#include "scene.hpp"

namespace lucerna {

// A part of a canvas, in pixels.
struct Part {
    int x = 0, y = 0;
    int width = 0, height = 0;
};

// A picture on a canvas: rows of pixels from the top, each 0xAARRGGBB; clear
// where nothing is. The canvas goes round both ways: what would lie over its
// end lies at its beginning. So whatever shows stays where it is on the canvas
// when the eye moves (a ring buffer, for rows and columns).
struct Picture {
    int width = 0, height = 0;
    int left = 0, top = 0;   // Where it begins on the canvas,
    int wide = 0, high = 0;  // which is so wide and high.
    const std::uint32_t *canvas = nullptr;

    // All of its pixels, row after row.
    std::vector<std::uint32_t> pixels() const;
};

class Painter {
   public:
    // Paints the scene as it is at a tick into a picture of so many pixels,
    // [scale] pixels a voxel. True if the picture is another than the last.
    bool paint(const Scene &scene, int width, int height, int scale, long tick);
    Picture picture() const;
    // The parts of the canvas that were painted then.
    std::vector<Part> painted() const;

   private:
    // The blocks of a cell, from 12 voxels under the ground to 52 over it.
    static constexpr int kLayers = 16;
    static constexpr int kUnder = 12;
    static constexpr int kFlat = kCellBlocks * kCellBlocks;
    // It is painted by patches, so many pixels wide and high.
    static constexpr int kPatch = 32;

    // What a dot may be too, as more bits of its matter: of what stands on the
    // ground on an upper edge, which is lit, or in the shade around it; and of
    // anything solid on the rim of its top, where light glints.
    static constexpr std::uint8_t kEdge = 8;
    static constexpr std::uint8_t kAround = 16;
    static constexpr std::uint8_t kRim = 32;

    // A pixel of a model seen from the eye.
    struct Dot {
        std::int16_t x, y;    // From where the cell's far corner is, on the ground.
        std::uint16_t depth;  // How near it is, and which face it is of.
        std::uint8_t r, g, b;
        std::uint8_t matter;
        std::uint16_t facet;  // Which of the sprite's it is of.
    };
    // A voxel of a model that shows.
    struct Facet {
        std::uint8_t x, y;   // Where it is in its cell,
        std::int8_t high;    // how many voxels high, from the model's foot,
        std::uint8_t faces;  // and which of its three do, a bit for each.
        int spot() const { return y / kBlockVoxels * kCellBlocks + x / kBlockVoxels; }
    };
    struct Sprite {
        std::vector<Dot> dots;   // Line by line, and
        std::vector<int> lines;  // where in them each line begins, from `top` on, and the last one ends.
        std::vector<Facet> facets;
        Body body;  // What of it stops light, if it casts a shade, and how far it reaches as it stands.
        std::uint64_t key = 0;
        // How many voxels of each block are solid.
        std::array<std::uint8_t, kLayers * kFlat> solid{};
        int clear = -1;  // How high the highest glass of it is, below 0 if there is none.
        int tall = 0;    // How many voxels high it is, with a layer of air.
        // The first and last column and row it has a dot in.
        int left = 0, top = 0, right = 0, bottom = 0;
        std::uint64_t shown = 0;  // By which painting it last was.
    };
    // How much of something there is on each block of a cell for each of the three
    // faces of a voxel, and for one on a rim, 256 for all of it.
    using Falls = std::array<std::array<std::uint16_t, kFlat>, 4>;
    // A lamp that is near what is lit, and 1 for every cell it gets to.
    struct Lit {
        const Lamp *lamp;
        Field cells;
    };
    // How much of the light there comes from a lamp.
    struct Beam {
        const Lamp *lamp;
        Falls falls{};
    };
    // What the light does to the blocks that something stands on, as many as
    // are in a cell.
    struct Shade {
        std::array<std::array<std::uint16_t, 3>, kFlat> light{};  // 256 for a colour as it is.
        std::array<std::uint8_t, kLayers * kFlat> open{};         // 255 where nothing stands about.
        std::array<std::uint16_t, kFlat> past{};                  // How much of the ground is as it is remembered, 256 for all of it.
        Falls falls{};                                            // How much of the light gets to a face,
        std::vector<Beam> beams;                                  // and what of that comes from each lamp.
        std::uint64_t sum = 0;                                    // Of all of it: another for another light.
    };
    // Which facets of a thing a lamp does not get to, as others stand before them:
    // as long as they and all else about it are the same, so is that.
    struct Dark {
        std::vector<bool> facets;
        std::uint64_t shown = 0;  // By which painting it last was.
    };
    struct Cast {
        const Beam *beam;
        const std::vector<bool> *facets;
        std::uint64_t sum;
    };

    // And what water does: how much of each colour it keeps there; how high its face
    // is; and in what light, nullptr for one that is only remembered.
    struct Water {
        std::array<std::uint32_t, kFlat> keeps{};
        int face = 0;
        const Shade *shade = nullptr;
        std::uint64_t sum = 0;
    };

    // What stands in the scene, or is seen in its water, upside down; and what of
    // that shows: how, and where from the first patch that does.
    struct Standing {
        const Placed *thing;
        int frame;
        bool mirrored = false;
        Sprite *sprite = nullptr;
        std::vector<Cast> casts{};  // What others take from it of the light.
        // How high above the ground its foot is: upside down as far under the face of
        // the lowest water, a voxel under the ground, as its head is above that.
        int foot() const { return mirrored ? -2 - thing->z - sprite->tall : thing->z; }
        // Where its cell begins as it stands, in voxels.
        Place place() const;
    };
    // Who stands before a thing, and where on that its shade can be.
    struct Before {
        const Standing *one;
        Box part;
    };
    struct Shown {
        const Placed *thing;
        const Sprite *sprite;
        const std::vector<Cast> *casts;
        const Shade *shade;
        const Water *water;
        const Color *mark;
        int left, top;
        std::int32_t near;  // How near its foot is.
        bool mirrored;
    };

    // A ring on the water as it is now: its middle and how far from there it has
    // run, in voxels, how far behind that the water is stirred, how bright it is
    // and to which side the most, into how many parts it falls, which of them are
    // missing, 0 for none, else one of so many, and how high that water is.
    struct Swell {
        double x, y, front, stirs;
        double crest, toX, toY;
        int parts, gaps, face;
        std::uint64_t sum;
    };
    // The face of the water at a voxel: how many voxels aside and under it is what
    // it mirrors, and how much of the light there, of 256, a ring throws back.
    struct Wave {
        int aside = 0;
        int under = 0;
        int crest = 0;
        std::array<std::uint16_t, 3> light{};
    };
    // What shows at a pixel, and how near that is, 0 for nothing.
    struct Image {
        std::int32_t near = 0;
        std::uint32_t color = 0;
    };
    // All that does: what is solid, the water over that and how much it keeps of what
    // is behind it, and the nearest of what else is seen through.
    struct Seen {
        Image solid, water, veil;
        std::uint32_t keeps = 0;
    };
    // The images on a row of patches, for the waters of a height, so many voxels under
    // them: of nothing that is no higher.
    struct Mirror {
        int under;
        std::vector<Image> images;
    };

    // The first of the blocks a thing stands on, as many from the level's
    // corner. What is beside its cell stands on those nearest to it.
    static std::pair<int, int> block(const Placed &thing);
    void find(const Scene &scene, std::vector<Standing> &all);
    Sprite draw(const Scene &scene, const Standing &one) const;
    std::vector<Dot> raise(std::vector<Dot> &dots, int wide, int left, int above) const;
    void shade(const Scene &scene, const std::vector<Standing> &all);
    static void shine(const std::vector<Lit> &lamps, const std::pair<int, int> &first, Shade &shade);
    void cast(const Scene &scene, const std::vector<Standing> &all, std::vector<Standing> &lit);
    static std::vector<bool> behind(const Standing &one, const Lamp &lamp, const std::vector<Before> &before);
    int falls(const Dot &dot, const Facet &facet, const Shown &one) const;
    void sink(const Scene &scene, const std::vector<Standing> &all);
    void follow(int width, int height, int left, int top);
    std::size_t patch(int column, int row) const;
    // Whether a dot is of water: what the ground has of glass is.
    static bool isWater(const Dot &dot, const Placed &thing) { return dot.matter == kGlass && thing.z <= -kUnder; }
    std::uint32_t shown(const Dot &dot, const Shown &one) const;
    void paintRow(int row, const std::vector<Shown> &shown);
    template <typename Visit>
    void eachDot(const Shown &one, int from, int to, Visit visit) const;
    void blit(const Shown &one, int from, const std::vector<int> &lines, std::vector<Seen> &seen) const;
    std::uint32_t drowned(const Seen &one, const Wave &wave, const Image &image) const;
    std::vector<Swell> swells(const Scene &scene) const;
    bool stirs(const Swell &swell, int column, int row) const;
    Wave wave(int x, int y, std::int32_t near, const std::vector<const Swell *> &swells) const;

    // The canvas: whole patches, on which the level goes round and round, so
    // that each patch of it has its own place there.
    int wide_ = 0, high_ = 0;
    std::vector<std::uint32_t> pixels_;
    int width_ = 0, height_ = 0;
    int left_ = 0, top_ = 0;       // Where the picture begins, from the level's corner,
    int firstX_ = 0, firstY_ = 0;  // and the first patch of it that shows.
    int scale_ = 0;
    std::uint64_t changes_ = ~std::uint64_t{0};
    std::uint64_t set_ = 0;
    std::unordered_map<std::uint64_t, Sprite> sprites_;
    std::uint64_t paints_ = 0;  // How many paintings there were.
    std::vector<Mark> marks_;   // As last painted,
    std::vector<int> frames_;   // and the frame of every thing,
    Color dark_;                // and the colour of what no light falls on.

    const Model pane_ = Model::pane();  // What a mark lies on where there is no ground.

    // The light on all that shows in it, by where that stands.
    std::map<std::pair<int, int>, Shade> shades_;
    std::map<std::pair<int, int>, Water> waters_;  // And the water, by where that is,
    std::set<int> images_;                         // and how far under it the images are that any of it mirrors.
    std::unordered_map<std::uint64_t, Dark> darks_;
    int farthest_ = 0;  // The least x and y together of any thing: the one farthest from the eye.

    // What each patch shows, as one sum, once they are painted: it is painted
    // again only when that is another (the Dirty Flag pattern, for every patch
    // its own); and which are to be painted now.
    int patchesWide_ = 0, patchesHigh_ = 0;
    std::vector<std::uint64_t> patches_;
    std::vector<std::uint8_t> stale_;
    // On which of them water shows, 0 for none, else 1 more than how far under it at
    // the most is what it mirrors, in voxels; and the rings that run on it.
    std::vector<std::uint8_t> wet_;
    std::vector<Swell> swells_;

    Crew crew_;  // Sprites are drawn and rows of patches painted by whoever is free.
};

}  // namespace lucerna
