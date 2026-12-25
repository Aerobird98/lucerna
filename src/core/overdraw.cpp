#include "core/overdraw.hpp"

#include "core/utf8.hpp"

namespace lucerna {

namespace {

std::string utf8(std::u32string_view text) {
    std::string out;
    for (char32_t c : text) appendUtf8(out, c);
    return out;
}

std::string at(int x, int y) { return std::to_string(x) + "," + std::to_string(y); }

}  // namespace

void Overdraw::begin(int cols, int rows) {
    texts_ = Cells<int>(cols, rows, -1);
    written_.clear();
}

std::string Overdraw::put(int x, int y) const {
    return texts_.inside(x, y) ? "" : "put off the grid at " + at(x, y);
}

std::string Overdraw::print(int x, int y, std::u32string_view text, bool covers) {
    if (text.empty()) return "";
    int last = x + static_cast<int>(text.size()) - 1;
    if (!texts_.inside(x, y) || !texts_.inside(last, y)) return "text off the grid at " + at(x, y) + ": " + utf8(text);
    int id = static_cast<int>(written_.size());
    written_.emplace_back(text);
    std::string fault;
    for (int i = 0; i < static_cast<int>(text.size()); i++) {
        if (text[static_cast<std::size_t>(i)] == U' ') continue;
        int &on = texts_.at(x + i, y);
        if (on >= 0 && !covers && fault.empty()) {
            fault = "text over text at " + at(x + i, y) + ": " + utf8(text) + " over " + utf8(written_[on]);
        }
        on = id;
    }
    return fault;
}

std::string Overdraw::fill(int x, int y, int width, int height) {
    if (width <= 0 || height <= 0) return "";
    if (!texts_.inside(x, y) || !texts_.inside(x + width - 1, y + height - 1)) {
        return "fill off the grid at " + at(x, y) + " " + std::to_string(width) + "x" + std::to_string(height);
    }
    for (int row = y; row < y + height; row++) {
        for (int column = x; column < x + width; column++) texts_.at(column, row) = -1;
    }
    return "";
}

}  // namespace lucerna
