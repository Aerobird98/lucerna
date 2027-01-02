// The models of the voxel view: small bodies of coloured cubes, read from
// files of MagicaVoxel (.vox), with the frames they move by. Knows nothing
// of SDL or Nox.
//
// A model is loaded once and shown in as many places as it stands in (the
// Flyweight pattern): a scene (scene.hpp) says where, the painter
// (painter.hpp) draws it.
#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lucerna {

// A level's cell is so many voxels wide and deep, and light falls on
// blocks of so many voxels.
constexpr int kCellVoxels = 32;
constexpr int kBlockVoxels = 4;
constexpr int kCellBlocks = kCellVoxels / kBlockVoxels;
// So many voxels high it is at most, and so many frames it has.
constexpr int kMostHigh = 64;
constexpr int kMostFrames = 1 << 12;

// What a voxel is made of: a solid stops the look, glass and a cloud are
// seen through, and what glows gives its own colour whatever light falls
// on it. The bits of one number.
enum Matter : std::uint8_t { kSolid = 0,
                             kGlow = 1,
                             kGlass = 2,
                             kCloud = 4 };

// The sides of a voxel: the top, toward y and toward x, which are the three that are seen
// from above; those that look away from them; and any of one on a rim, where light glints.
enum Face : std::uint8_t { kTop = 0,
                           kToY = 1,
                           kToX = 2,
                           kBottom = 3,
                           kFromY = 4,
                           kFromX = 5,
                           kRimmed = 6 };

struct Voxel {
    std::uint8_t x = 0, y = 0, z = 0;
    std::uint8_t color = 0;  // Its place in the model's palette.
};

struct Paint {
    std::uint8_t r = 0, g = 0, b = 0;
    std::uint8_t matter = kSolid;
};

// Whether what is of a matter shows what is behind it.
inline bool through(std::uint8_t matter) { return (matter & (kGlass | kCloud)) != 0; }

// A voxel of a cell turned by so many quarters, from x to y; from 4 on it is
// its mirror image that is turned, by 4 quarters less.
Voxel turned(Voxel voxel, int turn);

// The voxels of a cell as bits: a word for each row along x, row beside row
// along y, and layer over layer.
using Rows = std::vector<std::uint32_t>;
// The row that a voxel is in; and all rows turned, as a voxel is.
inline std::size_t rowOf(const Voxel &voxel) { return static_cast<std::size_t>(voxel.z) * kCellVoxels + voxel.y; }
Rows turned(Rows rows, int turn);

// Where air gets to from the four sides of a cell, through all that is open.
Rows aired(const Rows &open);

// Some quarters of a cell, a bit for each: the lowest for the one toward x and
// y, the next ones on from x to y.
Rows quarters(unsigned corners);

class Model {
   public:
    // Reads a .vox file: its models are the frames, the shape of its scene
    // says from which tick each shows, its palette and materials what they
    // are made of. Nothing, with why in [error], if it is not one, is wider
    // than a cell, higher than kMostHigh or has more than kMostFrames.
    static std::optional<Model> read(std::string_view bytes, std::string &error);
    // A pane of dark glass over all of a cell, a voxel high.
    static Model pane();

    // Whether it stands in the light: a lamp casts its shade.
    bool casts = false;
    // Whether it is ground to stand on (Scene::ground).
    bool firm = false;

    // Only what of it is at these places.
    Model part(const Rows &places) const;
    // As it stands on another, turned by so many quarters: raised, or let down,
    // until it touches that but is nowhere in it.
    Model atop(const Model &other, int turn) const;
    // Where it has a voxel at rest, turned by so many quarters.
    Rows places(int turn) const;
    // Where the colours of a flat one, turned by so many quarters, land as it falls from above on
    // what is solid: in each column on the highest voxel it can, a blade of grass, a step or the
    // ground. Each of these in its colour.
    std::vector<Voxel> landed(int turn, const Rows &solid) const;

    // The frame that shows at a tick, counted from any time.
    int frameAt(long tick) const;
    // How many ticks go by until all begins again.
    int round() const { return round_; }
    bool moves() const { return starts_.size() > 1; }

    // The voxels of a frame, and which of them are of the part that it is: a part
    // is as solid as it is in the whole.
    const std::vector<Voxel> &voxels(int frame) const { return frames_[static_cast<std::size_t>(frame)]; }
    bool holds(const Voxel &voxel) const;
    const Rows &held() const { return part_; }  // Nothing for the whole.
    // Only those of the part, turned by so many quarters: visit(voxel) for each.
    template <typename Visit>
    void each(int frame, int turn, Visit visit) const {
        for (const Voxel &voxel : voxels(frame)) {
            if (holds(voxel)) visit(turned(voxel, turn));
        }
    }
    const Paint &paint(std::uint8_t color) const { return palette_[color]; }

   private:
    std::vector<std::vector<Voxel>> frames_;
    std::vector<int> starts_;  // From which tick of the round each entry of order_ shows,
    std::vector<int> order_;   // and which frame that is.
    int round_ = 1;
    Rows part_;  // The places of the part that it is, nothing for the whole.
    std::vector<Paint> palette_ = std::vector<Paint>(256);
};

}  // namespace lucerna
