#include "monkey.hpp"

#include "script.hpp"
#include "tape.hpp"

namespace lucerna {

std::vector<std::string> Monkey::frame(int cols, int rows, const Offers &offered) {
    static const std::vector<std::string> kKeys = [] {
        std::vector<std::string> keys = {"up", "down", "left", "right", "enter", "escape", "space", "tab",
                                         "backspace", "pageup", "pagedown", "home", "end", ".", ",", "/",
                                         "shift+.", "shift+,", "shift+/", "f1",
                                         // A controller's: the names are Pad's (core/pad.hpp).
                                         "pad_a", "pad_b", "pad_x", "pad_y", "pad_lb", "pad_rb", "pad_lt", "pad_rt",
                                         "pad_ls", "pad_rs", "pad_start", "pad_view", "pad_up", "pad_down",
                                         "pad_left", "pad_right"};
        for (char c = 'a'; c <= 'z'; c++) {
            keys.emplace_back(1, c);
            keys.push_back("shift+" + std::string(1, c));
        }
        for (char c = '0'; c <= '9'; c++) keys.emplace_back(1, c);
        for (char c = '1'; c <= '9'; c++) keys.push_back("keypad_" + std::string(1, c));
        return keys;
    }();
    std::vector<std::string> lines;
    // About one thing in four frames: as fast as a game is played, slow
    // enough for it to answer.
    if (below(4) != 0 || cols <= 0 || rows <= 0) return lines;
    if (offered) {
        // Nothing offered: the game is busy (walking on its own, say), and
        // a player mostly lets it be, but now and then breaks in.
        std::vector<std::vector<std::string>> offers = offered();
        if (offers.empty()) {
            if (below(4) != 0) return lines;
        } else if (below(2) == 0) {
            return offers[static_cast<std::size_t>(below(static_cast<int>(offers.size())))];
        }
    }
    int roll = below(100);
    int x = below(cols);
    int y = below(rows);
    if (roll < 70) {
        lines.push_back(tape::key(kKeys[static_cast<std::size_t>(below(static_cast<int>(kKeys.size())))]));
    } else if (roll < 85) {
        lines.push_back(tape::hover(x, y));
        lines.push_back(tape::click(x, y, below(4) == 0 ? "right" : "left"));
    } else if (roll < 93) {
        lines.push_back(tape::hover(x, y));
    } else if (roll < 96) {
        lines.push_back(tape::hold(x, y));
    } else if (roll == 96 && below(2) == 0) {
        // Put away, as a phone puts a program away for another (and may
        // never bring it back): the game keeps what it must, and goes on.
        lines.push_back(tape::away());
    } else if (roll < 97) {
        // Another window, a phone or a tablet: the game lays itself out
        // anew, and every screen of it is drawn on more sizes of grid.
        Display display;
        display.width = 320 + below(2241);
        display.height = 320 + below(1281);
        display.density = 1 + below(3) * 0.5;
        display.touch = below(2) == 0;
        display.platform = display.touch ? "android" : "linux";
        lines.push_back(tape::display(display));
    } else if (roll == 97) {
        int byX = below(cols) - cols / 2;
        int byY = below(rows) - rows / 2;
        lines.push_back(tape::slide(byX / 3.0, byY / 3.0));
    } else {
        // One roll after the other: the order in which a call's arguments
        // are worked out is the compiler's (gcc and clang differ).
        int toX = below(cols);
        int toY = below(rows);
        lines.push_back(tape::hover(toX, toY));
        lines.push_back(tape::dragging(x, y, toX, toY));
        // (Or it is on its way still, for what comes next.)
        if (below(2) == 0) {
            lines.push_back(tape::drag(x, y, toX, toY));
            lines.push_back(tape::leave());
        }
    }
    return lines;
}

}  // namespace lucerna
