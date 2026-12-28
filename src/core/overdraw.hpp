// What a picture has drawn into a grid, to tell drawing that is likely a
// mistake: anything written off the grid, and text over text of the same
// picture that has no background of its own to cover it. A game run to be
// checked (a test, a proof, a monkey: Script::setStrict) fails on it, at
// the line that drew it. Nothing here knows about Nox.
#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "cells.hpp"

namespace lucerna {

class Overdraw {
   public:
    // A new picture on a grid of cols x rows: nothing drawn yet.
    void begin(int cols, int rows);
    // Each says what is wrong with the drawing, "" if nothing is, and
    // takes note of it.
    std::string put(int x, int y) const;
    std::string print(int x, int y, std::u32string_view text, bool covers);
    std::string fill(int x, int y, int width, int height);
    void clear() { begin(texts_.width(), texts_.height()); }
    bool fits(int cols, int rows) const { return cols == texts_.width() && rows == texts_.height(); }

   private:
    // Whether so many cells from there on are all on the grid.
    bool holds(int x, int y, long long width, long long height) const;

    Cells<int> texts_{0, 0};               // For each cell, which text is on it; -1: none.
    std::vector<std::u32string> written_;  // The texts of the picture.
};

}  // namespace lucerna
