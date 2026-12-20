#include "view.hpp"

#include <algorithm>

namespace lucerna {

View::~View() {
    if (texture_ != nullptr) SDL_DestroyTexture(texture_);
}

void View::setFont(Font font) {
    font_ = std::move(font);
    if (tiles_ && !Atlas::fits(font_, *tiles_)) tiles_.reset();
    atlas_.reset();
}

void View::setTiles(std::optional<Tileset> tiles) {
    tiles_ = std::move(tiles);
    atlas_.reset();
}

int View::unit() const { return tiles_ ? std::max(font_.unit(), tiles_->size()) : font_.unit(); }

bool View::prepare(int scale) {
    if (atlas_ && atlas_->scale() == scale) return true;

    atlas_.emplace(font_, scale, tiles_ ? &*tiles_ : nullptr);

    if (texture_ != nullptr) SDL_DestroyTexture(texture_);
    texture_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, atlas_->width(),
                                 atlas_->height());
    if (texture_ == nullptr) {
        error_ = std::string("Cannot make the glyph texture: ") + SDL_GetError();
        atlas_.reset();
        return false;
    }
    // White glyphs whose alpha is the coverage, and tiles: the vertex
    // colour tints them.
    SDL_UpdateTexture(texture_, nullptr, atlas_->pixels().data(), atlas_->width() * 4);
    SDL_SetTextureBlendMode(texture_, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(texture_, SDL_SCALEMODE_NEAREST);
    return true;
}

void View::measure() {
    // The room for the grid: the window, less what a phone's rounded
    // corners and camera cut out of it.
    offsetX_ = 0;
    offsetY_ = 0;
    SDL_GetCurrentRenderOutputSize(renderer_, &width_, &height_);
    SDL_Rect safe{};
    if (SDL_GetRenderSafeArea(renderer_, &safe) && safe.w > 0 && safe.h > 0) {
        offsetX_ = safe.x;
        offsetY_ = safe.y;
        width_ = safe.w;
        height_ = safe.h;
    }
}

bool View::draw(const Grid &grid, const Animations &animations, const std::unordered_map<char32_t, char32_t> &letters,
                double time) {
    measure();
    int width = width_;
    int height = height_;
    int offsetX = offsetX_;
    int offsetY = offsetY_;
    cols_ = grid.cols();
    rows_ = grid.rows();
    if (cols_ == 0 || rows_ == 0) return true;
    int fit = std::min(width / cols_, height / rows_);
    if (!prepare(std::max(1, fit / unit()))) return false;
    int cellSize = atlas_->cellSize();
    cellSize_ = cellSize;
    left_ = offsetX + (width - cols_ * cellSize) / 2;
    top_ = offsetY + (height - rows_ * cellSize) / 2;

    const Atlas &atlas = *atlas_;
    float texWidth = static_cast<float>(atlas.width());
    float texHeight = static_cast<float>(atlas.height());
    auto quad = [&](int x, int y, int slot, Color color) {
        int first = static_cast<int>(vertices_.size());
        float x0 = static_cast<float>(left_ + x * cellSize);
        float y0 = static_cast<float>(top_ + y * cellSize);
        float x1 = x0 + cellSize;
        float y1 = y0 + cellSize;
        float u0 = atlas.slotX(slot) / texWidth;
        float v0 = atlas.slotY(slot) / texHeight;
        float u1 = (atlas.slotX(slot) + cellSize) / texWidth;
        float v1 = (atlas.slotY(slot) + cellSize) / texHeight;
        SDL_FColor c{color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, 1.0f};
        vertices_.push_back({{x0, y0}, c, {u0, v0}});
        vertices_.push_back({{x1, y0}, c, {u1, v0}});
        vertices_.push_back({{x1, y1}, c, {u1, v1}});
        vertices_.push_back({{x0, y1}, c, {u0, v1}});
        for (int k : {0, 1, 2, 0, 2, 3}) indices_.push_back(first + k);
    };

    vertices_.clear();
    indices_.clear();
    // Backgrounds first, then glyphs over them, all in one call.
    for (int y = 0; y < rows_; y++) {
        for (int x = 0; x < cols_; x++) quad(x, y, 0, grid.at(x, y).bg);
    }
    for (int y = 0; y < rows_; y++) {
        for (int x = 0; x < cols_; x++) {
            const Cell &cell = grid.at(x, y);
            if (cell.glyph == U' ') continue;
            char32_t glyph = animations.empty() ? cell.glyph : animations.frame(cell.glyph, x, y, time);
            if (!letters.empty()) {
                auto drawn = letters.find(glyph);
                if (drawn != letters.end()) glyph = drawn->second;
            }
            quad(x, y, atlas.slot(glyph), cell.fg);
        }
    }

    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);
    SDL_RenderGeometry(renderer_, texture_, vertices_.data(), static_cast<int>(vertices_.size()), indices_.data(),
                       static_cast<int>(indices_.size()));
    SDL_RenderPresent(renderer_);
    return true;
}

std::optional<std::pair<int, int>> View::cellAt(float x, float y) const {
    if (cellSize_ == 0) return std::nullopt;
    float column = (x - left_) / cellSize_;
    float row = (y - top_) / cellSize_;
    if (column < 0 || row < 0 || column >= cols_ || row >= rows_) return std::nullopt;
    return std::make_pair(static_cast<int>(column), static_cast<int>(row));
}

}  // namespace lucerna
