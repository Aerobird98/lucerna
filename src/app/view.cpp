#include "view.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace lucerna {

// Seconds between two frames of the voxels: they move in ticks, all at once.
static constexpr double kTick = 0.15;

View::~View() {
    if (texture_ != nullptr) SDL_DestroyTexture(texture_);
    if (under_ != nullptr) SDL_DestroyTexture(under_);
}

void View::drawWith(SDL_Renderer *renderer) {
    renderer_ = renderer;
    texture_ = under_ = nullptr;
    atlas_.reset();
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

    renew();
    atlas_.emplace(font_, scale, tiles_ ? &*tiles_ : nullptr);

    if (texture_ != nullptr) SDL_DestroyTexture(texture_);
    texture_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, atlas_->width(),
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

bool View::picture(const Scene &scene, double time) {
    const int width = scene.width * cellSize_;
    const int height = scene.height * cellSize_;
    const long tick = static_cast<long>(time / kTick);
    among_ = scene.eye.has_value();
    bool another = false;
    std::vector<Part> parts;
    if (among_) {
        another = tracer_.paint(scene, std::max(1, width / scene.grain), std::max(1, height / scene.grain), tick);
        if (another) parts = {{0, 0, tracer_.picture().wide, tracer_.picture().high}};
    } else {
        // A cell of a level is a diamond, two pixels wide for each voxel of its
        // side.
        int scale = std::max(1, static_cast<int>(std::lround(scene.zoom * cellSize_ / (2 * kCellVoxels))));
        another = painter_.paint(scene, width, height, scale, tick);
        if (another) parts = painter_.painted();
    }
    changed_ = changed_ || another;
    // The texture is the painter's canvas: only what was painted goes to it.
    Picture picture = among_ ? tracer_.picture() : painter_.picture();
    if (under_ == nullptr || underWidth_ != picture.wide || underHeight_ != picture.high) {
        if (under_ != nullptr) SDL_DestroyTexture(under_);
        under_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, picture.wide, picture.high);
        if (under_ == nullptr) {
            error_ = std::string("Cannot make the texture of the voxels: ") + SDL_GetError();
            return false;
        }
        SDL_SetTextureScaleMode(under_, SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(under_, SDL_BLENDMODE_NONE);
        underWidth_ = picture.wide;
        underHeight_ = picture.high;
        parts = {{0, 0, picture.wide, picture.high}};
    }
    for (const Part &part : parts) {
        SDL_Rect where{part.x, part.y, part.width, part.height};
        SDL_UpdateTexture(under_, &where, picture.canvas + static_cast<std::ptrdiff_t>(part.y) * picture.wide + part.x, picture.wide * 4);
    }
    return true;
}

bool View::draw(const Grid &grid, const Animations &animations, const std::unordered_map<char32_t, char32_t> &letters,
                const Scene &scene, double time) {
    measure();
    changed_ = false;
    cols_ = grid.cols();
    rows_ = grid.rows();
    if (cols_ == 0 || rows_ == 0) return true;
    if (!prepare(cellSide(width_, height_, cols_, rows_, unit()) / unit())) return false;
    int cellSize = atlas_->cellSize();
    cellSize_ = cellSize;
    left_ = offsetX_ + (width_ - cols_ * cellSize) / 2;
    top_ = offsetY_ + (height_ - rows_ * cellSize) / 2;

    bool open = false;
    now_.clear();
    for (int y = 0; y < rows_; y++) {
        for (int x = 0; x < cols_; x++) {
            Cell &cell = now_.emplace_back(grid.at(x, y));
            open = open || cell.open;
            if (cell.glyph == U' ') continue;
            cell.glyph = animations.frame(cell.glyph, x, y, time);
            if (auto drawn = letters.find(cell.glyph); drawn != letters.end()) cell.glyph = drawn->second;
        }
    }
    open = open && scene.width > 0 && scene.height > 0;
    if (open && !picture(scene, time)) return false;
    std::array<int, 7> places{width_, height_, offsetX_, offsetY_, cols_, scene.left, scene.top};
    changed_ = changed_ || now_ != shown_ || places != places_ || !keep_.empty();
    if (!changed_) return true;
    std::swap(now_, shown_);
    places_ = places;

    const Atlas &atlas = *atlas_;
    float texWidth = static_cast<float>(atlas.width());
    float texHeight = static_cast<float>(atlas.height());
    auto quad = [&](int x, int y, int slot, Color color, float alpha = 1.0f) {
        int first = static_cast<int>(vertices_.size());
        float x0 = static_cast<float>(left_ + x * cellSize);
        float y0 = static_cast<float>(top_ + y * cellSize);
        float x1 = x0 + cellSize;
        float y1 = y0 + cellSize;
        float u0 = atlas.slotX(slot) / texWidth;
        float v0 = atlas.slotY(slot) / texHeight;
        float u1 = (atlas.slotX(slot) + cellSize) / texWidth;
        float v1 = (atlas.slotY(slot) + cellSize) / texHeight;
        SDL_FColor c{color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, alpha};
        vertices_.push_back({{x0, y0}, c, {u0, v0}});
        vertices_.push_back({{x1, y0}, c, {u1, v0}});
        vertices_.push_back({{x1, y1}, c, {u1, v1}});
        vertices_.push_back({{x0, y1}, c, {u0, v1}});
        for (int k : {0, 1, 2, 0, 2, 3}) indices_.push_back(first + k);
    };

    vertices_.clear();
    indices_.clear();
    // Backgrounds first, then glyphs over them, all in one call.
    auto cells = [&](auto each) {
        const Cell *cell = shown_.data();
        for (int y = 0; y < rows_; y++) {
            for (int x = 0; x < cols_; x++) each(x, y, *cell++);
        }
    };
    cells([&](int x, int y, const Cell &cell) {
        // (What shows under a dimmed cell is dimmed by black over it.)
        if (!cell.open) {
            quad(x, y, 0, cell.bg);
        } else if (cell.under < 255) {
            quad(x, y, 0, kBlack, 1.0f - cell.under / 255.0f);
        }
    });
    cells([&](int x, int y, const Cell &cell) {
        if (cell.glyph != U' ') quad(x, y, atlas.slot(cell.glyph), cell.fg);
    });

    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);
    if (open) {
        // The canvas goes round, so it lies side by side four times, and the
        // picture is a window on that.
        Picture shown = among_ ? tracer_.picture() : painter_.picture();
        SDL_Rect window{left_ + scene.left * cellSize, top_ + scene.top * cellSize, scene.width * cellSize, scene.height * cellSize};
        SDL_SetRenderClipRect(renderer_, &window);
        if (among_) {
            SDL_FRect where{static_cast<float>(window.x), static_cast<float>(window.y), static_cast<float>(window.w), static_cast<float>(window.h)};
            SDL_RenderTexture(renderer_, under_, nullptr, &where);
        }
        for (int y : {0, shown.high}) {
            for (int x : {0, shown.wide}) {
                if (among_) continue;
                SDL_FRect where{static_cast<float>(window.x - shown.left + x), static_cast<float>(window.y - shown.top + y), static_cast<float>(shown.wide), static_cast<float>(shown.high)};
                SDL_RenderTexture(renderer_, under_, nullptr, &where);
            }
        }
        SDL_SetRenderClipRect(renderer_, nullptr);
    }
    SDL_RenderGeometry(renderer_, texture_, vertices_.data(), static_cast<int>(vertices_.size()), indices_.data(),
                       static_cast<int>(indices_.size()));
    if (!keep_.empty()) {
        SDL_Surface *shown = SDL_RenderReadPixels(renderer_, nullptr);
        if (shown == nullptr || !SDL_SavePNG(shown, keep_.c_str())) std::cerr << "lucerna: cannot keep the picture: " << SDL_GetError() << "\n";
        SDL_DestroySurface(shown);
        keep_.clear();
    }
    SDL_RenderPresent(renderer_);
    return true;
}

std::optional<std::pair<int, int>> View::cellAt(float x, float y) const {
    if (cellSize_ == 0) return std::nullopt;
    auto [column, row] = placeAt(x, y);
    if (column < 0 || row < 0 || column >= cols_ || row >= rows_) return std::nullopt;
    return std::make_pair(static_cast<int>(column), static_cast<int>(row));
}

std::pair<double, double> View::placeAt(float x, float y) const {
    double side = std::max(1, cellSize_);
    return {(x - left_) / side, (y - top_) / side};
}

}  // namespace lucerna
