// How soon a game has its next frame while its picture stays as it is and no
// display says when (app/play.cpp): soon, for what may come of the last change
// or press, and only a few times a second once nothing has moved for a while.
// A game that waits for its player costs next to nothing then.
#pragma once

namespace lucerna {

class Pace {
   public:
    static constexpr double kFrame = 1.0 / 60;  // Seconds from one frame to the next,
    static constexpr double kIdle = 0.1;        // and with nothing moving,
    static constexpr double kCalm = 1;          // which is after so many of them.

    // A frame that took so many seconds is over; [moved]: it changed the
    // picture, or something was pressed or is heard to change. Gives how old
    // it is to be when the next one comes.
    double after(double seconds, bool moved) {
        still_ = moved ? 0 : still_ + seconds;
        return still_ < kCalm ? kFrame : kIdle;
    }

   private:
    double still_ = 0;
};

}  // namespace lucerna
