// The screen of a script that failed: its error on the grid, with what
// can be done about it.
#pragma once

#include <string>
#include <vector>

#include "../core/grid.hpp"

namespace lucerna {

// A button of the error screen: the cells it takes (columns from `from`
// up to `to`, rows from `top` up to `bottom`), and what it does
// ("reload", "save", "quit").
struct ErrorButton {
    int from, to, top, bottom;
    std::string action;
};

// Fills the grid with the script's error, under the buttons of what can
// be done and a note on where its proof is; gives the buttons. Whatever
// the grid is, nothing is cut: a button that has no room beside the last
// goes under it, and a line longer than the grid goes on in the next row.
// For a finger a button is three rows high, as a game's are.
std::vector<ErrorButton> showError(Grid &grid, const std::string &error, const std::string &note, bool touch);

}  // namespace lucerna
