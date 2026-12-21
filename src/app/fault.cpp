// The screen of a script that failed (fault.hpp).
#include <algorithm>
#include <cstdlib>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../core/color.hpp"
#include "../core/grid.hpp"
#include "../core/utf8.hpp"
#include "fault.hpp"

namespace lucerna {

// Fills the grid with the script's error, under the buttons of what can
// be done and a note on where its proof is; gives the buttons. Whatever
// the grid is, nothing is cut: a button that has no room beside the last
// goes under it, and a line longer than the grid goes on in the next row.
// For a finger a button is three rows high, as a game's are.
std::vector<ErrorButton> showError(Grid &grid, const std::string &error, const std::string &note, bool touch) {
    Color red = Color::fromHex(0xff6060);
    Color text = Color::fromHex(0xe0e0e0);
    Color button = Color::fromHex(0x402020);
    grid.clear(Color::fromHex(0x200808));
    int row = 0;
    // A text from the row on, a line of it a row, wrapped to the grid.
    auto write = [&](const std::string &words, Color color) {
        std::size_t width = static_cast<std::size_t>(std::max(grid.cols() - 2, 1));
        std::size_t start = 0;
        while (start <= words.size() && row < grid.rows()) {
            std::size_t end = words.find('\n', start);
            if (end == std::string::npos) end = words.size();
            std::u32string line = decodeUtf8(std::string_view(words).substr(start, end - start));
            for (std::size_t at = 0; at < line.size() || at == 0; at += width) {
                if (row >= grid.rows()) break;
                grid.print(1, row++, std::u32string_view(line).substr(at, width), color);
                if (line.empty()) break;
            }
            start = end + 1;
        }
    };
    write("The script failed.", red);
    row++;
    std::vector<ErrorButton> buttons;
    int high = touch ? 3 : 1;
    int x = 1;
    for (auto [label, action] : {std::pair{" Load again (F5) ", "reload"}, std::pair{" Save the proof (S) ", "save"},
                                 std::pair{" Quit (Esc) ", "quit"}}) {
        std::u32string shown = decodeUtf8(label);
        int width = static_cast<int>(shown.size());
        if (x > 1 && x + width > grid.cols() - 1) {
            x = 1;
            row += high + 1;
        }
        for (int y = row; y < row + high; y++) grid.print(x, y, std::u32string(shown.size(), U' '), red, button);
        grid.print(x, row + high / 2, shown, red, button);
        buttons.push_back({x, x + width, row, row + high, action});
        x += width + 2;
    }
    row += high + 1;
    if (!note.empty()) {
        write(note, red);
        row++;
    }
    write(error, text);
    return buttons;
}

}  // namespace lucerna
