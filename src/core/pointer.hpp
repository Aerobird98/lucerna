// What a mouse or a finger does on the grid, made out of its raw events:
// a click, a hold (a long press), a drag from one cell to another, and
// the cell it is over. The same for both, so that a game played by touch
// needs nothing of its own.
//
// The left button (a finger is one) clicks when it is let go on the cell
// it went down on. Kept down there for holdSeconds it is a hold instead,
// and moved to another cell while down it is a drag; neither clicks when
// it is let go. The other buttons click as they go down.
#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace lucerna {

struct PointerEvent {
    enum class Kind { Hover,   // Over another cell: x, y.
                      Leave,   // Over no cell any more.
                      Click,   // x, y, button.
                      Hold,    // x, y.
                      Drag };  // From fromX, fromY to the cell x, y.
    Kind kind;
    int x = 0;
    int y = 0;
    int fromX = 0;
    int fromY = 0;
    std::string button;

    friend bool operator==(const PointerEvent &, const PointerEvent &) = default;
};

class Pointer {
   public:
    using Cell = std::optional<std::pair<int, int>>;

    double holdSeconds = 0.4;

    // The pointer is over [cell] now, or over none.
    std::vector<PointerEvent> move(Cell cell);
    // A button ("left", "right", "middle") went down or up there.
    std::vector<PointerEvent> down(Cell cell, const std::string &button);
    // [gone]: the pointer is no more once it is up, as a finger is.
    std::vector<PointerEvent> up(Cell cell, const std::string &button, bool gone);
    // Time passed.
    std::vector<PointerEvent> tick(double seconds);

   private:
    enum class State { Up,
                       Pressed,
                       Held,
                       Dragging };
    void hover(Cell cell, std::vector<PointerEvent> &out);

    Cell over_;
    State state_ = State::Up;
    std::pair<int, int> pressed_{0, 0};
    double time_ = 0;
};

}  // namespace lucerna
