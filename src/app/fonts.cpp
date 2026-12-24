#include "fonts.hpp"

#include <SDL3/SDL.h>

#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

#include "../font/atlas.hpp"

namespace lucerna {

namespace {

// A picture's pixels as RGBA, row by row with no padding.
struct Pixels {
    std::vector<std::uint8_t> bytes;
    int width = 0;
    int height = 0;
};

std::optional<Pixels> pixelsOf(SDL_Surface *surface, std::string &error) {
    SDL_Surface *rgba = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
    if (rgba == nullptr) {
        error = SDL_GetError();
        return std::nullopt;
    }
    Pixels pixels{{}, rgba->w, rgba->h};
    std::size_t row = static_cast<std::size_t>(rgba->w) * 4;
    pixels.bytes.resize(row * rgba->h);
    for (int y = 0; y < rgba->h; y++) {
        std::memcpy(&pixels.bytes[y * row], static_cast<const std::uint8_t *>(rgba->pixels) + static_cast<std::size_t>(y) * rgba->pitch, row);
    }
    SDL_DestroySurface(rgba);
    return pixels;
}

// ASCII in white, on black or on nothing, each character in its place in
// the grid.
SDL_Surface *drawBuiltin(bool transparent, std::string &error) {
    constexpr int kSize = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
    SDL_Surface *surface = SDL_CreateSurface(16 * kSize, 16 * kSize, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *renderer = surface != nullptr ? SDL_CreateSoftwareRenderer(surface) : nullptr;
    if (renderer == nullptr) {
        error = std::string("Cannot draw the built-in font: ") + SDL_GetError();
        if (surface != nullptr) SDL_DestroySurface(surface);
        return nullptr;
    }
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, transparent ? 0 : 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    for (int c = 33; c < 127; c++) {
        char text[2] = {static_cast<char>(c), '\0'};
        int column = c % 16;
        int row = c / 16;
        SDL_RenderDebugText(renderer, static_cast<float>(column * kSize), static_cast<float>(row * kSize), text);
    }
    SDL_RenderPresent(renderer);
    SDL_DestroyRenderer(renderer);
    return surface;
}

}  // namespace

std::optional<Font> builtinFont(std::string &error) {
    SDL_Surface *surface = drawBuiltin(false, error);
    if (surface == nullptr) return std::nullopt;
    std::optional<Pixels> pixels = pixelsOf(surface, error);
    SDL_DestroySurface(surface);
    if (!pixels) return std::nullopt;
    return Font::fromPixels(pixels->bytes.data(), pixels->width, pixels->height, error);
}

bool saveBuiltinFont(const std::string &path, std::string &error) {
    SDL_Surface *surface = drawBuiltin(true, error);
    if (surface == nullptr) return false;
    bool saved = SDL_SavePNG(surface, path.c_str());
    if (!saved) error = "Cannot write " + path + ": " + SDL_GetError();
    SDL_DestroySurface(surface);
    return saved;
}

// What [make] makes of the pixels of a PNG file, read through the game's
// reader: [what] says in an error what the file was to be.
template <typename Make>
static auto load(const Reader &read, const char *what, const std::string &path, std::string &error, Make make)
    -> decltype(make(Pixels{})) {
    std::string bytes;
    SDL_Surface *surface = nullptr;
    if (read(path, bytes)) {
        surface = SDL_LoadPNG_IO(streamOf(bytes), true);
    } else {
        SDL_SetError("no such file");
    }
    if (surface == nullptr) {
        error = std::string("Cannot read the ") + what + " " + path + ": " + SDL_GetError();
        return std::nullopt;
    }
    std::optional<Pixels> pixels = pixelsOf(surface, error);
    SDL_DestroySurface(surface);
    auto made = pixels ? make(*pixels) : std::nullopt;
    if (!made) error = std::string("Cannot use the ") + what + " " + path + ": " + error;
    return made;
}

Sheet loadLooks(const Reader &read, const ScreenConfig &config, const Font &builtin, std::string &error) {
    Sheet looks{builtin, std::nullopt};
    if (!config.sheet.empty()) {
        auto sheet = load(read, "sheet", config.sheet, error, [&](const Pixels &pixels) {
            return cutSheet(pixels.bytes.data(), pixels.width, pixels.height, error);
        });
        return sheet ? std::move(*sheet) : looks;
    }
    if (!config.font.empty()) {
        auto font = load(read, "font", config.font, error, [&](const Pixels &pixels) {
            return Font::fromPixels(pixels.bytes.data(), pixels.width, pixels.height, error);
        });
        if (!font) return looks;
        looks.font = std::move(*font);
    }
    if (!config.tiles.empty()) {
        int size = config.tileSize > 0 ? config.tileSize : looks.font.unit();
        looks.tiles = load(read, "tiles", config.tiles, error, [&](const Pixels &pixels) {
            return Tileset::fromPixels(pixels.bytes.data(), pixels.width, pixels.height, size, error);
        });
        if (looks.tiles && !Atlas::fits(looks.font, *looks.tiles)) {
            error = "Cannot use the tiles " + config.tiles + ": tiles of " + std::to_string(looks.tiles->size()) +
                    " pixels do not fit a font of " + std::to_string(looks.font.unit()) +
                    " (one must be a whole multiple of the other)";
            looks.tiles.reset();
        }
    }
    return looks;
}

}  // namespace lucerna
