#include "screens.hpp"

#include <cstdio>
#include <sstream>

namespace lucerna {

namespace {

std::string hex(std::uint64_t number) {
    char text[17];
    std::snprintf(text, sizeof text, "%016llx", static_cast<unsigned long long>(number));
    return text;
}

}  // namespace

Screens::Screens(const std::filesystem::path &file) {
    if (!file.empty()) file_.open(file, std::ios::binary);
}

std::string Screens::all() const { return hex(all_); }

void Screens::frame(long frame, const Grid &grid) {
    all_ = grid.hash(all_);
    if (!file_.is_open()) return;
    file_ << frame << " " << hex(all_) << "\n";
    std::uint64_t shown = grid.hash(kHashStart);
    if (shown == last_) return;
    last_ = shown;
    // Each row's text, then its colours: runs of cells of the same, as
    // COUNT:FOREGROUND/BACKGROUND.
    std::istringstream rows(grid.text());
    int y = 0;
    for (std::string row; std::getline(rows, row) && y < grid.rows(); y++) {
        file_ << "| " << row << "\n~";
        for (int x = 0; x < grid.cols();) {
            const Cell &cell = grid.at(x, y);
            int run = 1;
            while (x + run < grid.cols() && grid.at(x + run, y).fg == cell.fg && grid.at(x + run, y).bg == cell.bg) run++;
            char colors[32];
            std::snprintf(colors, sizeof colors, " %d:%02x%02x%02x/%02x%02x%02x", run, cell.fg.r, cell.fg.g, cell.fg.b,
                          cell.bg.r, cell.bg.g, cell.bg.b);
            file_ << colors;
            x += run;
        }
        file_ << "\n";
    }
}

}  // namespace lucerna
