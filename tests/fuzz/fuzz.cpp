// Fuzzers (Clang's libFuzzer) for what the engine reads from files it is
// given and did not make: a package (a .lucerna file, or the one fused to
// a program), a proof, the pictures of a font, a sheet or tiles, and a
// model of voxels. Each is built from this file as its own program
// (LUCERNA_FUZZ in CMakeLists.txt), fed bytes made up to find what reads
// them wrongly; the sanitizers it is built with stop it where memory is
// misused. See docs/tools.md.

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include "font/atlas.hpp"
#include "font/font.hpp"
#include "font/sheet.hpp"
#include "font/tiles.hpp"
#include "pack/pack.hpp"
#include "script/proof.hpp"
#include "voxel/model.hpp"

using namespace lucerna;

#if defined(LUCERNA_FUZZ_PACK)

// A package: opened, every file read, and what it says of itself.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t *data, std::size_t size) {
    std::string error;
    std::optional<Package> package = Package::open(std::string(reinterpret_cast<const char *>(data), size), error);
    if (package) {
        for (const std::string &name : package->names()) {
            std::string bytes;
            package->read(name, bytes);
        }
        infoText(package->info());
    }
    parseInfo(std::string(reinterpret_cast<const char *>(data), size));
    return 0;
}

#elif defined(LUCERNA_FUZZ_PROOF)

// A proof: read, and what is read is the same when written and read again.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t *data, std::size_t size) {
    std::string why;
    std::optional<Proof> proof = Proof::read(std::string_view(reinterpret_cast<const char *>(data), size), why);
    if (!proof) return 0;
    proof->frames();
    std::optional<Proof> again = Proof::read(proof->write(), why);
    if (!again || again->version != proof->version || again->game != proof->game ||
        again->entropy != proof->entropy || again->files != proof->files || again->error != proof->error ||
        again->report != proof->report || again->tape != proof->tape) {
        std::abort();
    }
    return 0;
}

#elif defined(LUCERNA_FUZZ_MODEL)

// A model: read, and at any tick it shows one of the frames it has, each
// voxel within a cell.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t *data, std::size_t size) {
    std::string error;
    std::optional<Model> model = Model::read(std::string_view(reinterpret_cast<const char *>(data), size), error);
    if (!model) return 0;
    for (long tick : {-1L, 0L, 1L, 77L, 1L << 20}) {
        for (const Voxel &voxel : model->voxels(model->frameAt(tick))) {
            if (voxel.x >= kCellVoxels || voxel.y >= kCellVoxels || voxel.z >= 64) std::abort();
        }
    }
    return 0;
}

#elif defined(LUCERNA_FUZZ_PICTURE)

// A picture: its first bytes say how wide and high it is and the size of a
// tile, the rest are its pixels (zeros where they end). Cut as a font, a
// sheet and tiles, and what comes out laid into an atlas.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t *data, std::size_t size) {
    if (size < 3) return 0;
    int width = (1 + data[0] % 128) * 4;  // Up to 512: a sheet of 16 glyphs of 32 pixels.
    int height = (1 + data[1] % 128) * 4;
    int tile = 1 + data[2] % 32;
    std::vector<std::uint8_t> rgba(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4);
    for (std::size_t i = 3; i < size && i - 3 < rgba.size(); i++) rgba[i - 3] = data[i];
    std::string error;
    std::optional<Font> font = Font::fromPixels(rgba.data(), width, height, error);
    std::optional<Tileset> tiles = Tileset::fromPixels(rgba.data(), width, height, tile, error);
    std::optional<Sheet> sheet = cutSheet(rgba.data(), width, height, error);
    if (font) {
        const Tileset *fitting = tiles && Atlas::fits(*font, *tiles) ? &*tiles : nullptr;
        Atlas atlas(*font, 1 + data[2] % 3, fitting);
    }
    if (sheet) {
        Atlas atlas(sheet->font, 1, sheet->tiles && Atlas::fits(sheet->font, *sheet->tiles) ? &*sheet->tiles : nullptr);
    }
    return 0;
}

#endif
