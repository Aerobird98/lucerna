// What a hand does: a pointer, a pad, and the pace of the frames that wait for it.
#include <optional>
#include <string>
#include <vector>

#include "core/pace.hpp"
#include "core/pad.hpp"
#include "core/pointer.hpp"
#include "test.hpp"

using namespace lucerna;

// A mouse or a finger: clicks, holds and drags out of its raw events.
TEST(Pointer) {
    using Kind = PointerEvent::Kind;
    using Events = std::vector<PointerEvent>;
    auto at = [](int x, int y) { return Pointer::Cell(std::make_pair(x, y)); };
    PointerEvent hover34{Kind::Hover, 3, 4, 0, 0, ""};
    PointerEvent leave{Kind::Leave, 0, 0, 0, 0, ""};
    {
        // A click is the left button let go where it went down.
        Pointer pointer;
        CHECK(pointer.move(at(3, 4)) == Events{hover34});
        CHECK(pointer.move(at(3, 4)).empty());
        CHECK(pointer.down(at(3, 4), "left").empty());
        CHECK(pointer.tick(0.1).empty());
        CHECK((pointer.up(at(3, 4), "left", false) == Events{{Kind::Click, 3, 4, 0, 0, "left"}}));
        // The other buttons click as they go down.
        CHECK((pointer.down(at(3, 4), "right") == Events{{Kind::Click, 3, 4, 0, 0, "right"}}));
        CHECK(pointer.up(at(3, 4), "right", false).empty());
        CHECK(pointer.move(std::nullopt) == Events{leave});
    }
    {
        // Kept down, it is a hold, once, and no click.
        Pointer pointer;
        pointer.move(at(3, 4));
        pointer.down(at(3, 4), "left");
        CHECK(pointer.tick(0.3).empty());
        CHECK((pointer.tick(0.2) == Events{{Kind::Hold, 3, 4, 0, 0, ""}}));
        CHECK(pointer.tick(1).empty());
        CHECK(pointer.up(at(3, 4), "left", false).empty());
    }
    {
        // A finger trembles: let go a cell off, it still clicks where it
        // went down, and kept down there it still holds.
        Pointer pointer;
        pointer.down(at(3, 4), "left");
        CHECK((pointer.move(at(4, 5)) == Events{{Kind::Hover, 4, 5, 0, 0, ""}}));
        CHECK((pointer.up(at(4, 5), "left", false) == Events{{Kind::Click, 3, 4, 0, 0, "left"}}));
        pointer.down(at(4, 5), "left");
        pointer.move(at(5, 5));
        CHECK((pointer.tick(0.5) == Events{{Kind::Hold, 4, 5, 0, 0, ""}}));
    }
    {
        // Moved farther while down, it is a drag once it is let go, from
        // where it went down to where it is let go, and no click or hold; on
        // its way it says so.
        Pointer pointer;
        pointer.move(at(3, 4));
        pointer.down(at(3, 4), "left");
        CHECK((pointer.move(at(5, 4)) == Events{{Kind::Hover, 5, 4, 0, 0, ""}, {Kind::Dragging, 5, 4, 3, 4, ""}}));
        CHECK(pointer.tick(1).empty());
        CHECK((pointer.move(at(3, 4)) == Events{{Kind::Hover, 3, 4, 0, 0, ""}, {Kind::Dragging, 3, 4, 3, 4, ""}}));
        CHECK((pointer.move(at(6, 6)) == Events{{Kind::Hover, 6, 6, 0, 0, ""}, {Kind::Dragging, 6, 6, 3, 4, ""}}));
        CHECK((pointer.up(at(6, 6), "left", false) == Events{{Kind::Drag, 6, 6, 3, 4, ""}}));
        CHECK((pointer.move(at(5, 5)) == Events{{Kind::Hover, 5, 5, 0, 0, ""}}));
        // Let go off the grid, it is nothing, and near where it went down too.
        pointer.down(at(5, 5), "left");
        pointer.move(at(8, 5));
        CHECK(pointer.up(std::nullopt, "left", false).empty());
        pointer.down(at(5, 5), "left");
        pointer.move(at(8, 5));
        CHECK((pointer.move(at(6, 4)) == Events{{Kind::Hover, 6, 4, 0, 0, ""}, {Kind::Dragging, 5, 5, 5, 5, ""}}));
        CHECK(pointer.up(at(6, 4), "left", false).empty());
    }
    {
        // A finger comes down from nowhere and is gone when it is up.
        Pointer pointer;
        CHECK(pointer.down(at(3, 4), "left") == Events{hover34});
        CHECK((pointer.up(at(3, 4), "left", true) == Events{{Kind::Click, 3, 4, 0, 0, "left"}, leave}));
        CHECK(pointer.down(at(3, 4), "left") == Events{hover34});
        pointer.tick(0.5);
        CHECK(pointer.up(at(3, 4), "left", true) == Events{leave});
        // Off the grid nothing clicks.
        CHECK(pointer.down(std::nullopt, "left").empty());
        CHECK(pointer.up(std::nullopt, "left", true).empty());
    }
    {
        // Dropped, a drag is none.
        Pointer pointer;
        pointer.down(at(3, 4), "left");
        CHECK(!pointer.dragging());
        pointer.move(at(8, 4));
        CHECK(pointer.dragging());
        pointer.drop();
        CHECK(!pointer.dragging() && pointer.up(at(8, 4), "left", false).empty());
    }
    {
        // One finger slides nothing, two what is between them; farther
        // apart they are turns of the wheel.
        Fingers fingers;
        fingers.down(1, 10, 10);
        CHECK(!fingers.two() && fingers.move(1, 12, 10).x == 0);
        fingers.down(2, 22, 10);
        CHECK(fingers.two());
        Fingers::Done done = fingers.move(1, 12, 14);
        CHECK(done.x == 0 && done.y == 2 && done.nearer == 0);
        CHECK(fingers.move(2, 32, 14).nearer == 2);
        CHECK(fingers.move(2, 21, 14).nearer == -2);
        // The one that is left points at nothing until it is up too.
        fingers.up(1);
        CHECK(fingers.two() && fingers.move(2, 40, 14).x == 0);
        fingers.up(2);
        CHECK(!fingers.two());
    }
    {
        // A mouse that drags slides what is under it, from where it went
        // down, where the game has it so, and is no drag then.
        auto place = [&](int x, int y) { return Hands::Place{at(x, y), x + 0.5, y + 0.5}; };
        for (bool slides : {false, true}) {
            Hands hands;
            hands.slides = slides;
            hands.move(place(3, 4), false);
            hands.down(place(3, 4), "left", false);
            CHECK(hands.move(place(4, 4), false).x == 0);
            Hands::Done done = hands.move(place(8, 3), false);
            CHECK(done.events.size() == (slides ? 1 : 2) && done.x == (slides ? 5 : 0) && done.y == (slides ? -1 : 0));
            done = hands.move(place(9, 3), false);
            CHECK(done.x == (slides ? 1 : 0) && done.y == 0);
            CHECK(hands.up(place(9, 3), "left", false).events.size() == (slides ? 0 : 1));
            CHECK(hands.move(place(12, 3), false).x == 0);
        }
        // A finger does not, and with two down the first is no mouse.
        Hands hands;
        hands.slides = true;
        CHECK(hands.touch(1, place(3, 4)).events.empty());
        hands.down(place(3, 4), "left", true);
        Hands::Done swiped = hands.move(place(9, 4), true);
        CHECK(swiped.x == 0 && swiped.events.size() == 2);
        CHECK((hands.touch(2, place(20, 4)).events == Events{leave}));
        CHECK(hands.move(place(5, 4), true).events.empty() && hands.down(place(5, 4), "left", true).events.empty());
        CHECK(hands.stroke(1, place(5, 4)).x == 1);
        CHECK(hands.up(place(5, 4), "left", true).events.empty());
        hands.lift(1);
        hands.lift(2);
        // The wheel turns when it has gone all of a turn.
        CHECK(hands.wheel(0.6).nearer == 0 && hands.wheel(0.6).nearer == 1 && hands.wheel(-2.2).nearer == -2);
        CHECK(hands.leave().events.empty());
    }
}

TEST(Pad) {
    using Keys = std::vector<std::string>;
    Pad pad;
    // A button is a key as it goes down, once.
    CHECK(pad.button(Pad::Button::A, true) == Keys{"pad_a"});
    CHECK(pad.button(Pad::Button::A, true).empty());
    CHECK(pad.button(Pad::Button::A, false).empty());
    CHECK(pad.button(Pad::Button::View, true) == Keys{"pad_view"});
    // A trigger is one pulled past half, and again only once let go.
    CHECK(pad.axis(Pad::Axis::Lt, 0.3).empty());
    CHECK(pad.axis(Pad::Axis::Lt, 0.8) == Keys{"pad_lt"});
    CHECK(pad.axis(Pad::Axis::Lt, 0.4).empty());
    CHECK(pad.axis(Pad::Axis::Lt, 0.9).empty());
    CHECK(pad.axis(Pad::Axis::Lt, 0.1).empty());
    CHECK(pad.axis(Pad::Axis::Lt, 0.6) == Keys{"pad_lt"});
    CHECK(pad.axis(Pad::Axis::Rt, 1.0) == Keys{"pad_rt"});
    // The D-pad: a direction when taken, two of it a diagonal, and it
    // repeats while kept.
    CHECK(pad.button(Pad::Button::Up, true) == Keys{"pad_up"});
    CHECK(pad.tick(0.2).empty());
    CHECK(pad.tick(0.2) == Keys{"pad_up"});
    CHECK(pad.tick(0.1).empty());
    CHECK(pad.tick(0.05) == Keys{"pad_up"});
    CHECK(pad.button(Pad::Button::Right, true) == Keys{"pad_upright"});
    CHECK(pad.button(Pad::Button::Up, false) == Keys{"pad_right"});
    CHECK(pad.button(Pad::Button::Right, false).empty());
    CHECK(pad.tick(1).empty());
    // The left stick is the same keys, in eight directions; the right
    // stick has its own.
    CHECK(pad.axis(Pad::Axis::LeftX, -0.3).empty());
    CHECK(pad.axis(Pad::Axis::LeftX, -0.9) == Keys{"pad_left"});
    CHECK(pad.axis(Pad::Axis::LeftY, 0.9) == Keys{"pad_downleft"});
    CHECK(pad.axis(Pad::Axis::LeftX, 0.0) == Keys{"pad_down"});
    CHECK(pad.axis(Pad::Axis::LeftY, 0.1).empty());
    CHECK(pad.axis(Pad::Axis::RightY, -1.0) == Keys{"pad2_up"});
    CHECK(pad.axis(Pad::Axis::RightX, 1.0) == Keys{"pad2_upright"});
    CHECK(pad.tick(0.4) == Keys{"pad2_upright"});
}

// A game whose picture stands still has its frames as a display would give
// them for a while, and then a few a second, until something moves again.
TEST(Pace) {
    Pace pace;
    CHECK(pace.after(0.02, true) == Pace::kFrame);
    double calm = 0;
    while (pace.after(0.02, false) == Pace::kFrame) calm += 0.02;
    CHECK(calm > Pace::kCalm - 0.05 && calm < Pace::kCalm);
    CHECK(pace.after(0.1, false) == Pace::kIdle);
    CHECK(pace.after(0.1, true) == Pace::kFrame);
    CHECK(pace.after(0.02, false) == Pace::kFrame);
}
