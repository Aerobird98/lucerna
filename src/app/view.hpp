// Draws the grid into the window: one texture with the glyph atlas, and the
// whole grid in one SDL_RenderGeometry call.
//
// The cells are square and as large as the window allows in whole pixels;
// what is left over is a black border around the grid. The atlas is drawn
// again whenever the size of a cell in pixels changes (the window was
// resized or moved to a display with another pixel density).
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
    explicit View(SDL_Renderer *renderer) : renderer_(renderer) {}
    ~View();
    View(const View &) = delete;
    View &operator=(const View &) = delete;

    // False, with error() set, if the atlas could not be made.
    bool draw(const Grid &grid);
    // The cell under a point in render coordinates, if it is on the grid.
    std::optional<std::pair<int, int>> cellAt(float x, float y) const;

    const std::string &error() const { return error_; }

   private:
    bool prepare(int cellSize);

    SDL_Renderer *renderer_;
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
