#include "fonts.hpp"

#include <SDL3/SDL.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace lucerna {

namespace {

// The pixels of a surface as RGBA, row by row with no padding.
bool pixelsOf(SDL_Surface *surface, std::vector<std::uint8_t> &pixels, int &width, int &height, std::string &error) {
    SDL_Surface *rgba = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
    if (rgba == nullptr) {
        error = SDL_GetError();
        return false;
    }
    width = rgba->w;
    height = rgba->h;
    pixels.resize(static_cast<std::size_t>(rgba->w) * rgba->h * 4);
    for (int y = 0; y < rgba->h; y++) {
        std::memcpy(&pixels[static_cast<std::size_t>(y) * rgba->w * 4],
                    static_cast<const std::uint8_t *>(rgba->pixels) + static_cast<std::size_t>(y) * rgba->pitch,
                    static_cast<std::size_t>(rgba->w) * 4);
    }
    SDL_DestroySurface(rgba);
    return true;
}

std::optional<Font> fromSurface(SDL_Surface *surface, std::string &error) {
    std::vector<std::uint8_t> pixels;
    int width = 0;
    int height = 0;
    if (!pixelsOf(surface, pixels, width, height, error)) return std::nullopt;
    return Font::fromPixels(pixels.data(), width, height, error);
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
    std::optional<Font> font = fromSurface(surface, error);
    SDL_DestroySurface(surface);
    return font;
}

bool saveBuiltinFont(const std::string &path, std::string &error) {
    SDL_Surface *surface = drawBuiltin(true, error);
    if (surface == nullptr) return false;
    bool saved = SDL_SavePNG(surface, path.c_str());
    if (!saved) error = "Cannot write " + path + ": " + SDL_GetError();
    SDL_DestroySurface(surface);
    return saved;
}

// The picture of a PNG file, read through the game's reader.
static SDL_Surface *picture(const Reader &read, const std::string &path) {
    std::string bytes;
    if (!read(path, bytes)) {
        SDL_SetError("no such file");
        return nullptr;
    }
    return SDL_LoadPNG_IO(streamOf(bytes), true);
}

std::optional<Sheet> loadSheet(const Reader &read, const std::string &path, std::string &error) {
    SDL_Surface *surface = picture(read, path);
    if (surface == nullptr) {
        error = "Cannot read the sheet " + path + ": " + SDL_GetError();
        return std::nullopt;
    }
    std::vector<std::uint8_t> pixels;
    int width = 0;
    int height = 0;
    std::optional<Sheet> sheet;
    if (pixelsOf(surface, pixels, width, height, error)) sheet = cutSheet(pixels.data(), width, height, error);
    if (!sheet) error = "Cannot use the sheet " + path + ": " + error;
    SDL_DestroySurface(surface);
    return sheet;
}

std::optional<Font> loadFont(const Reader &read, const std::string &path, std::string &error) {
    SDL_Surface *surface = picture(read, path);
    if (surface == nullptr) {
        error = "Cannot read the font " + path + ": " + SDL_GetError();
        return std::nullopt;
    }
    std::optional<Font> font = fromSurface(surface, error);
    if (!font) error = "Cannot use the font " + path + ": " + error;
    SDL_DestroySurface(surface);
    return font;
}

std::optional<Tileset> loadTiles(const Reader &read, const std::string &path, int size, std::string &error) {
    SDL_Surface *surface = picture(read, path);
    if (surface == nullptr) {
        error = "Cannot read the tiles " + path + ": " + SDL_GetError();
        return std::nullopt;
    }
    std::vector<std::uint8_t> pixels;
    int width = 0;
    int height = 0;
    std::optional<Tileset> tiles;
    if (pixelsOf(surface, pixels, width, height, error)) {
        tiles = Tileset::fromPixels(pixels.data(), width, height, size, error);
    }
    if (!tiles) error = "Cannot use the tiles " + path + ": " + error;
    SDL_DestroySurface(surface);
    return tiles;
}

}  // namespace lucerna
