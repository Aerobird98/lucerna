// What a mouse or a finger does on the grid, made out of its raw events:
// a click, a hold (a long press), a drag from one cell to another, a slide
// of what is under it, and the cell it is over. The same for both, so that a game played by touch
// needs nothing of its own.
#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace lucerna {

struct PointerEvent {
    enum class Kind { Hover,     // Over another cell: x, y.
                      Leave,     // Over no cell any more.
                      Click,     // x, y, button.
                      Hold,      // x, y.
                      Dragging,  // Down at fromX, fromY still, and to x, y by now.
                      Drag };    // Down at fromX, fromY, up at x, y.
    Kind kind;
    int x = 0;
    int y = 0;
    int fromX = 0;
    int fromY = 0;
    std::string button;

    friend bool operator==(const PointerEvent &, const PointerEvent &) = default;
};

// The left button (a finger is one) clicks when it is let go near the
// cell it went down on: no farther than `slop` cells, as a finger
// trembles and cells are small. Kept down there for holdSeconds it is a
// hold instead, and moved farther while down and let go it is a drag,
// from the cell it went down on to the one it is let go on, unless that is
// back near the first; neither clicks. The other buttons click as they go
// down.
class Pointer {
   public:
    using Cell = std::optional<std::pair<int, int>>;

    double holdSeconds = 0.4;
    int slop = 1;

    // The pointer is over [cell] now, or over none.
    std::vector<PointerEvent> move(Cell cell);
    // A button ("left", "right", "middle") went down or up there.
    std::vector<PointerEvent> down(Cell cell, const std::string &button);
    // [gone]: the pointer is no more once it is up, as a finger is.
    std::vector<PointerEvent> up(Cell cell, const std::string &button, bool gone);
    // Time passed.
    std::vector<PointerEvent> tick(double seconds);

    // Whether what is down has moved too far to click; and the press is
    // over, with nothing come of it.
    bool dragging() const { return state_ == State::Dragging; }
    void drop() { state_ = State::Up; }

   private:
    enum class State { Up,
                       Pressed,
                       Held,
                       Dragging };
    void hover(Cell cell, std::vector<PointerEvent> &out);
    bool near(const Cell &cell) const;

    Cell over_;
    State state_ = State::Up;
    std::pair<int, int> pressed_{0, 0};
    double time_ = 0;
};

// What two fingers do together: moved, they slide what is under them, and
// apart or together they bring it nearer or farther, as the wheel of a mouse
// does. Places are in cells of the grid, and parts of them.
class Fingers {
   public:
    struct Done {
        double x = 0, y = 0;  // How far it slid.
        int nearer = 0;       // How many turns of the wheel up, or down below 0.
    };

    void down(std::uint64_t finger, double x, double y);
    Done move(std::uint64_t finger, double x, double y);
    void up(std::uint64_t finger);
    // Whether two are down, or were and one still is: it points at nothing.
    bool two() const { return two_; }

   private:
    double apart() const;

    std::map<std::uint64_t, std::pair<double, double>> down_;
    bool two_ = false;
    double from_ = 0;  // How far apart they were at the last turn.
};

// The mouse and the fingers together, which play as one: a mouse with the
// left button down slides what is under it where the game has it so, and of
// more than one finger none points. Places are as those of Fingers, and the
// cell there is none off the grid.
class Hands {
   public:
    struct Done {
        std::vector<PointerEvent> events;
        double x = 0, y = 0;  // How far it slid.
        int nearer = 0;       // How many turns of the wheel up, or down below 0.
    };
    struct Place {
        Pointer::Cell cell;
        double x = 0, y = 0;
    };

    bool slides = false;  // Whether the game has it that a mouse slides.

    // The mouse, or the first finger as one ([finger]), was moved, left the
    // window, or a button of it went down or up.
    Done move(const Place &place, bool finger);
    Done leave();
    Done down(const Place &place, const std::string &button, bool finger);
    Done up(const Place &place, const std::string &button, bool finger);
    // The wheel was turned, by parts of a turn too.
    Done wheel(double turns);
    // A finger is on the glass, was moved there, or is up.
    Done touch(std::uint64_t finger, const Place &place);
    Done stroke(std::uint64_t finger, const Place &place);
    void lift(std::uint64_t finger) { fingers_.up(finger); }
    // Time passed.
    Done tick(double seconds) { return {pointer_.tick(seconds)}; }

   private:
    Pointer pointer_;
    Fingers fingers_;
    double fromX_ = 0, fromY_ = 0;  // Where the mouse went down, or last slid to.
    double turned_ = 0;             // How far the wheel turned, short of a whole turn.
};

}  // namespace lucerna
