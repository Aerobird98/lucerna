// Draws the grid into the window: one texture with the glyph atlas, and the
// whole grid in one SDL_RenderGeometry call.
//
// The cells are square, the font's unit times the largest whole scale the
// window allows, so that the pixel font stays sharp; what is left over is a
// black border around the grid. The atlas is drawn again whenever the scale
// changes (the window was resized or moved to a display with another pixel
// density) or another font is set.
#pragma once

#include <SDL3/SDL.h>

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../core/grid.hpp"
#include "../font/atlas.hpp"

namespace lucerna {

class View {
   public:
    View(SDL_Renderer *renderer, Font font) : renderer_(renderer), font_(std::move(font)) {}
    ~View();
    View(const View &) = delete;
    View &operator=(const View &) = delete;

    void setFont(Font font);
    const Font &font() const { return font_; }

    // False, with error() set, if the atlas could not be uploaded.
    bool draw(const Grid &grid);
    // The cell under a point in render coordinates, if it is on the grid.
    std::optional<std::pair<int, int>> cellAt(float x, float y) const;

    const std::string &error() const { return error_; }

   private:
    bool prepare(int scale);

    SDL_Renderer *renderer_;
    Font font_;
    SDL_Texture *texture_ = nullptr;
    std::optional<Atlas> atlas_;
    std::string error_;
    std::vector<SDL_Vertex> vertices_;
    std::vector<int> indices_;
    // Where the grid was last drawn, for cellAt.
    int cellSize_ = 0;
    int left_ = 0;
    int top_ = 0;
    int cols_ = 0;
    int rows_ = 0;
};

}  // namespace lucerna
