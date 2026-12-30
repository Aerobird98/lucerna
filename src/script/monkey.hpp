// The monkey: input by chance, as the lines of a tape (tape.hpp).
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "../core/splitmix.hpp"

namespace lucerna {

// A monkey: input by chance, for a game to be played by nothing that
// knows it (lucerna --monkey SEED). Each frame it may press a key (of
// those games commonly read: letters, digits, arrows, the keypad, enter,
// escape, a controller's buttons, ...), use the pointer on a cell of the
// grid, or now and then show the grid on a display of another size or
// kind or put the program away; the lines are tape lines, so its run is
// recorded, and a failure leaves a proof like any other. The same seed
// gives the same lines. A game that knows better says what a player could
// do (monkey of screen.run), and half the time the monkey does one of
// those: it gets past the menus and into the game. While the game offers
// nothing, it mostly waits.
class Monkey {
   public:
    explicit Monkey(std::uint64_t seed) : random_{seed} {}
    // What a game offers its monkey: each thing a player could do now, as
    // tape lines.
    using Offers = std::function<std::vector<std::vector<std::string>>()>;
    // What it does in a frame of a grid of cols x rows; often nothing.
    // Given [offered], half of what it does is one of those; while nothing
    // is offered it does a quarter as much.
    std::vector<std::string> frame(int cols, int rows, const Offers &offered = nullptr);

   private:
    int below(int n) { return static_cast<int>(random_.next() % static_cast<std::uint64_t>(n)); }
    SplitMix random_;
};

}  // namespace lucerna
