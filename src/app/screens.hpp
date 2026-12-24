// What the frames of a run showed, for a test to compare.
#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

#include "../core/grid.hpp"

namespace lucerna {

// What every frame showed, carried on from one to the next (Grid::hash): a
// test run says it at its end, so that runs on two systems that should be
// the same can be compared. --screens: that number after every frame, and
// the screen's text whenever it changed, to find where two such runs parted.
class Screens {
   public:
    // [file]: where that is written; empty for nowhere.
    explicit Screens(const std::filesystem::path &file);
    std::string all() const;
    void frame(long frame, const Grid &grid);

   private:
    static constexpr std::uint64_t kNone = 14695981039346656037ULL;  // Where Grid::hash begins.

    std::uint64_t all_ = kNone;
    std::uint64_t last_ = 0;  // The last screen written whole.
    std::ofstream file_;
};

}  // namespace lucerna
