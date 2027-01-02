#include "model.hpp"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <utility>

namespace lucerna {

namespace {

constexpr int kMostTicks = 1 << 16;

// The bytes of a chunk, read from the front. What is not there reads as
// nothing and leaves the reader failed.
class Bytes {
   public:
    explicit Bytes(std::string_view bytes) : left_(bytes) {}
    bool failed() const { return failed_; }
    bool atEnd() const { return left_.empty() || failed_; }
    std::string_view take(std::size_t count) {
        if (failed_ || count > left_.size()) {
            failed_ = true;
            return {};
        }
        std::string_view taken = left_.substr(0, count);
        left_.remove_prefix(count);
        return taken;
    }
    std::uint8_t byte() {
        std::string_view taken = take(1);
        return taken.empty() ? std::uint8_t{0} : static_cast<std::uint8_t>(taken[0]);
    }
    // A number of four bytes, the lowest first.
    std::int32_t number() {
        std::uint32_t value = 0;
        for (int i = 0; i < 4; i++) value |= static_cast<std::uint32_t>(byte()) << (8 * i);
        return static_cast<std::int32_t>(value);
    }
    std::size_t count() {
        std::int32_t value = number();
        if (value < 0) failed_ = true;
        return failed_ ? 0 : static_cast<std::size_t>(value);
    }
    std::string text() { return std::string(take(count())); }
    // Names with values, as the chunks of a scene have them.
    std::map<std::string, std::string> named() {
        std::map<std::string, std::string> out;
        for (std::size_t left = count(); left > 0 && !failed_; left--) {
            std::string name = text();
            out[name] = text();
        }
        return out;
    }

   private:
    std::string_view left_;
    bool failed_ = false;
};

std::uint8_t matterOf(const std::map<std::string, std::string> &material) {
    auto type = material.find("_type");
    if (type == material.end()) return kSolid;
    if (type->second == "_media") return kCloud;
    if (type->second == "_emit") return kGlow;
    if (type->second == "_glass") return material.contains("_emit") ? kGlass | kGlow : kGlass;
    return kSolid;
}

}  // namespace

std::optional<Model> Model::read(std::string_view bytes, std::string &error) {
    Bytes file(bytes);
    if (file.take(4) != "VOX ") {
        error = "it is not a file of MagicaVoxel";
        return std::nullopt;
    }
    file.number();  // The version of the format.
    Model model;
    int size[3] = {0, 0, 0};
    // The file is one chunk, MAIN, with all others in it, one after another.
    file.take(12);
    while (!file.atEnd()) {
        std::string_view name = file.take(4);
        std::size_t length = file.count();
        std::size_t inner = file.count();
        Bytes chunk(file.take(length));
        file.take(inner);
        if (name == "SIZE") {
            for (int &side : size) side = chunk.number();
            if (size[0] > kCellVoxels || size[1] > kCellVoxels || size[2] > kMostHigh) {
                error = "it is larger than a cell, 32 by 32 voxels and 64 high";
                return std::nullopt;
            }
        } else if (name == "XYZI") {
            std::vector<Voxel> &frame = model.frames_.emplace_back();
            for (std::size_t left = chunk.count(); left > 0 && !chunk.failed(); left--) {
                Voxel voxel{chunk.byte(), chunk.byte(), chunk.byte(), chunk.byte()};
                if (voxel.x >= size[0] || voxel.y >= size[1] || voxel.z >= size[2]) {
                    error = "it has a voxel outside its size";
                    return std::nullopt;
                }
                frame.push_back(voxel);
            }
        } else if (name == "RGBA") {
            // (The palette's first colour is number 1: 0 is no voxel.)
            for (std::size_t i = 1; i < 256; i++) {
                Paint &paint = model.palette_[i];
                paint.r = chunk.byte();
                paint.g = chunk.byte();
                paint.b = chunk.byte();
                chunk.byte();
            }
        } else if (name == "MATL") {
            std::int32_t color = chunk.number();
            std::uint8_t matter = matterOf(chunk.named());
            if (color > 0 && color < 256) model.palette_[static_cast<std::size_t>(color)].matter = matter;
        } else if (name == "nSHP" && model.order_.empty()) {
            chunk.number();
            chunk.named();
            for (std::size_t left = chunk.count(); left > 0 && !chunk.failed(); left--) {
                model.order_.push_back(chunk.number());
                std::map<std::string, std::string> about = chunk.named();
                auto from = about.find("_f");
                model.starts_.push_back(from == about.end() ? 0 : std::atoi(from->second.c_str()));
            }
        }
        if (chunk.failed()) file.take(bytes.size());  // A chunk cut short fails the file.
    }
    if (file.failed() || model.frames_.empty()) {
        error = "it is broken or empty";
        return std::nullopt;
    }
    if (model.frames_.size() > kMostFrames) {
        error = "it has too many frames";
        return std::nullopt;
    }
    // A file with no scene shows its models one after another, a tick each.
    if (model.order_.empty()) {
        for (std::size_t i = 0; i < model.frames_.size(); i++) {
            model.order_.push_back(static_cast<int>(i));
            model.starts_.push_back(static_cast<int>(i));
        }
    }
    for (std::size_t i = 0; i < model.order_.size(); i++) {
        bool known = model.order_[i] >= 0 && static_cast<std::size_t>(model.order_[i]) < model.frames_.size();
        bool later = i == 0 ? model.starts_[0] >= 0 : model.starts_[i] > model.starts_[i - 1];
        if (!known || !later || model.starts_[i] >= kMostTicks) {
            error = "its frames are out of order";
            return std::nullopt;
        }
    }
    model.starts_[0] = 0;
    model.round_ = model.starts_.back() + 1;
    return model;
}

Model Model::pane() {
    Model model;
    model.frames_.emplace_back();
    for (int i = 0; i < kCellVoxels * kCellVoxels; i++) {
        model.frames_[0].push_back({static_cast<std::uint8_t>(i % kCellVoxels), static_cast<std::uint8_t>(i / kCellVoxels), 0, 1});
    }
    model.starts_ = model.order_ = {0};
    model.palette_[1].matter = kGlass;
    return model;
}

int Model::frameAt(long tick) const {
    if (!moves()) return order_[0];
    int at = static_cast<int>(((tick % round_) + round_) % round_);
    auto next = std::upper_bound(starts_.begin(), starts_.end(), at);
    return order_[static_cast<std::size_t>(next - starts_.begin() - 1)];
}

Model Model::part(const Rows &places) const {
    Model part = *this;
    part.part_ = places;
    for (std::size_t i = 0; i < part_.size(); i++) part.part_[i] &= part_[i];
    return part;
}

Model Model::atop(const Model &other, int turn) const {
    // How high the other is at each place, and how far this one has to go up for it.
    std::vector<int> high(kCellVoxels * kCellVoxels, 0);
    auto under = [&](const Voxel &voxel) -> int & { return high[static_cast<std::size_t>(voxel.y) * kCellVoxels + voxel.x]; };
    other.each(other.frameAt(0), turn, [&](const Voxel &voxel) { under(voxel) = std::max(under(voxel), voxel.z + 1); });
    int up = -kMostHigh;
    for (int frame = 0; frame < static_cast<int>(frames_.size()); frame++) {
        each(frame, 0, [&](const Voxel &voxel) { up = std::max(up, under(voxel) - voxel.z); });
    }
    Model raised = *this;
    for (std::vector<Voxel> &frame : raised.frames_) {
        std::erase_if(frame, [&](const Voxel &voxel) { return voxel.z + up < 0 || voxel.z + up >= kMostHigh; });
        for (Voxel &voxel : frame) voxel.z = static_cast<std::uint8_t>(voxel.z + up);
    }
    const int rows = static_cast<int>(part_.size());
    for (int i = 0; i < rows; i++) {
        const int from = i - up * kCellVoxels;
        raised.part_[static_cast<std::size_t>(i)] = from >= 0 && from < rows ? part_[static_cast<std::size_t>(from)] : 0;
    }
    return raised;
}

Rows Model::places(int turn) const {
    Rows rows(kCellVoxels * kMostHigh, 0);
    each(frameAt(0), turn, [&](const Voxel &voxel) { rows[rowOf(voxel)] |= 1U << voxel.x; });
    return rows;
}

std::vector<Voxel> Model::landed(int turn, const Rows &solid) const {
    std::vector<Voxel> all;
    // (No higher above its foot than a cell is wide.)
    const int tall = std::min(kCellVoxels, static_cast<int>(solid.size()) / kCellVoxels - 1);
    for (Voxel drop : voxels(0)) {
        drop = turned(drop, turn);
        for (int z = tall - 1; z >= 0; z--) {
            drop.z = static_cast<std::uint8_t>(z);
            if (((solid[rowOf(drop)] & ~solid[rowOf(drop) + kCellVoxels]) >> drop.x & 1U) == 0) continue;
            all.push_back(drop);
            break;
        }
    }
    return all;
}

bool Model::holds(const Voxel &voxel) const {
    return part_.empty() || (part_[rowOf(voxel)] >> voxel.x & 1U) != 0;
}

Voxel turned(Voxel voxel, int turn) {
    if (turn >= 4) std::swap(voxel.x, voxel.y);
    for (int i = turn % 4; i > 0; i--) voxel = {static_cast<std::uint8_t>(kCellVoxels - 1 - voxel.y), voxel.x, voxel.z, voxel.color};
    return voxel;
}

// (Layer by layer: for a quarter its rows take each other's places, the last that of the first,
// and then x and y change, half the bits of half the rows at once, and half of these.)
Rows turned(Rows rows, int turn) {
    static_assert(kCellVoxels == 32);
    for (auto layer = rows.begin(); layer != rows.end(); layer += kCellVoxels) {
        auto across = [&] {
            std::uint32_t low = 0x0000FFFF;
            for (int half = kCellVoxels / 2; half > 0; half /= 2, low ^= low << half) {
                for (int i = 0; i < kCellVoxels; i = (i + half + 1) & ~half) {
                    const std::uint32_t other = (layer[i] >> half ^ layer[i + half]) & low;
                    layer[i] ^= other << half;
                    layer[i + half] ^= other;
                }
            }
        };
        if (turn >= 4) across();
        for (int i = turn % 4; i > 0; i--) {
            std::reverse(layer, layer + kCellVoxels);
            across();
        }
    }
    return rows;
}

// (It goes over the rows until it gets no farther, through a whole one at once.)
Rows aired(const Rows &open) {
    static_assert(kCellVoxels == 32);
    constexpr std::size_t kSide = kCellVoxels;
    Rows air(open.size(), 0);
    for (bool farther = true; farther;) {
        farther = false;
        for (std::size_t row = 0; row < air.size(); row++) {
            // From its ends, from the rows about it, and then along it.
            std::uint32_t in = air[row] | 1U << (kSide - 1) | 1U;
            in |= row % kSide > 0 ? air[row - 1] : ~0U;
            in |= row % kSide < kSide - 1 ? air[row + 1] : ~0U;
            if (row >= kSide) in |= air[row - kSide];
            if (row + kSide < air.size()) in |= air[row + kSide];
            in &= open[row];
            for (std::uint32_t last = 0; last != in;) {
                last = in;
                in |= (in << 1 | in >> 1) & open[row];
            }
            farther |= std::exchange(air[row], in) != in;
        }
    }
    return air;
}

Rows quarters(unsigned corners) {
    static_assert(kCellVoxels == 32);
    constexpr std::uint32_t kNear = 0x0000FFFF;
    Rows rows(kCellVoxels * kMostHigh, 0);
    for (std::size_t i = 0; i < rows.size(); i++) {
        const bool far = i % kCellVoxels >= kCellVoxels / 2;
        if ((corners >> (far ? 0 : 3) & 1U) != 0) rows[i] |= ~kNear;
        if ((corners >> (far ? 1 : 2) & 1U) != 0) rows[i] |= kNear;
    }
    return rows;
}

}  // namespace lucerna
