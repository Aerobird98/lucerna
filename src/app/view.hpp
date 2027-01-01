// Draws the grid into the window: one texture with the atlas of glyphs and
// tiles, and the whole grid in one SDL_RenderGeometry call.
//
// The cells are square, the font's unit times the largest whole scale the
// window allows, so that the pixel font stays sharp; what is left over is a
// black border around the grid. The atlas is drawn again whenever the scale
// changes (the window was resized or moved to a display with another pixel
// density) or another font or other tiles are set.
#pragma once

#include <SDL3/SDL.h>

#include <array>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../core/animation.hpp"
#include "../core/grid.hpp"
#include "../font/atlas.hpp"
#include "../voxel/painter.hpp"
#include "../voxel/tracer.hpp"

namespace lucerna {

class View {
   public:
    View(SDL_Renderer *renderer, Font font) : renderer_(renderer), font_(std::move(font)) {}
    ~View();
    View(const View &) = delete;
    View &operator=(const View &) = delete;

    void setFont(Font font);
    const Font &font() const { return font_; }
    // Tiles to draw beside the glyphs, or none.
    void setTiles(std::optional<Tileset> tiles);
    // The unit of the cells: the font's, or the tiles' if larger.
    int unit() const;

    // Draws the frame of every animated cell that shows [time] seconds in;
    // a character of [letters] with the glyph of the one it names; and where
    // cells are open, the picture of [scene] under them. What the window
    // shows already is not drawn again (the Dirty Flag pattern). False, with
    // error() set, if a texture could not be uploaded.
    bool draw(const Grid &grid, const Animations &animations, const std::unordered_map<char32_t, char32_t> &letters,
              const Scene &scene, double time);
    // Whether the last draw had anything new to show.
    bool changed() const { return changed_; }
    // The window lost what it showed: the next draw draws it anew.
    void renew() { shown_.clear(); }
    // Draws with another renderer: the last is gone, and its textures with it.
    void drawWith(SDL_Renderer *renderer);
    // Writes the next frame into a PNG file.
    void keepNext(std::string file) { keep_ = std::move(file); }
    // The cell under a point in render coordinates, if it is on the grid.
    std::optional<std::pair<int, int>> cellAt(float x, float y) const;
    // The same place in cells and parts of them, on the grid or off it.
    std::pair<double, double> placeAt(float x, float y) const;

    // Finds the room there is for the grid, in pixels; draw does it too.
    void measure();
    int width() const { return width_; }
    int height() const { return height_; }
    // The side of a cell as the grid was last drawn, in pixels; 0 before.
    int cellSize() const { return cellSize_; }

    const std::string &error() const { return error_; }

   private:
    bool prepare(int scale);
    // The picture of the scene as a texture, painted again if it changed
    // (changed_ says so).
    bool picture(const Scene &scene, double time);

    SDL_Renderer *renderer_;
    Font font_;
    std::optional<Tileset> tiles_;
    SDL_Texture *texture_ = nullptr;
    std::optional<Atlas> atlas_;
    std::string error_;
    Painter painter_;
    Tracer tracer_;                 // For an eye that is among the voxels:
    bool among_ = false;            // whether the last picture was of one.
    SDL_Texture *under_ = nullptr;  // The painter's canvas, and its size.
    int underWidth_ = 0;
    int underHeight_ = 0;
    std::string keep_;  // Where the next frame goes; empty: nowhere.
    std::vector<SDL_Vertex> vertices_;
    std::vector<int> indices_;
    // The cells as they show, an animated one its frame and a letter its
    // glyph: now, and in the window (none: it has to be drawn anew), with
    // what their places and that of the picture under them go by.
    std::vector<Cell> now_;
    std::vector<Cell> shown_;
    std::array<int, 7> places_{};
    bool changed_ = false;
    // Where the grid was last drawn, for cellAt.
    int cellSize_ = 0;
    int left_ = 0;
    int top_ = 0;
    int cols_ = 0;
    int rows_ = 0;
    int width_ = 0;
    int height_ = 0;
    int offsetX_ = 0;
    int offsetY_ = 0;
};

}  // namespace lucerna
