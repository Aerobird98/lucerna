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

}  // namespace

std::optional<Font> builtinFont(std::string &error) {
    // ASCII in white on black, each character in its place in the grid.
    constexpr int kSize = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
    SDL_Surface *surface = SDL_CreateSurface(16 * kSize, 16 * kSize, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *renderer = surface != nullptr ? SDL_CreateSoftwareRenderer(surface) : nullptr;
    std::optional<Font> font;
    if (renderer == nullptr) {
        error = std::string("Cannot draw the built-in font: ") + SDL_GetError();
    } else {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        for (int c = 33; c < 127; c++) {
            char text[2] = {static_cast<char>(c), '\0'};
            SDL_RenderDebugText(renderer, static_cast<float>(c % 16 * kSize), static_cast<float>(c / 16 * kSize),
                                text);
        }
        SDL_RenderPresent(renderer);
        font = fromSurface(surface, error);
        SDL_DestroyRenderer(renderer);
    }
    if (surface != nullptr) SDL_DestroySurface(surface);
    return font;
}

std::optional<Font> loadFont(const std::string &path, std::string &error) {
    SDL_Surface *surface = SDL_LoadPNG(path.c_str());
    if (surface == nullptr) {
        error = "Cannot read the font " + path + ": " + SDL_GetError();
        return std::nullopt;
    }
    std::optional<Font> font = fromSurface(surface, error);
    if (!font) error = "Cannot use the font " + path + ": " + error;
    SDL_DestroySurface(surface);
    return font;
}

std::optional<Tileset> loadTiles(const std::string &path, int size, std::string &error) {
    SDL_Surface *surface = SDL_LoadPNG(path.c_str());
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
