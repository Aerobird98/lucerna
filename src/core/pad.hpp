// What a game controller does, made out of its raw events into the names
// of keys, so that a game reads it as it reads the keyboard.
// The names are those of an Xbox controller, which SDL makes of the others
// too. This knows neither SDL nor what a game does with the names.
#pragma once

#include <string>
#include <vector>

namespace lucerna {

// The names it gives:
//
//   - a button going down is its name: "pad_a", "pad_b", "pad_x", "pad_y",
//     "pad_lb", "pad_rb", "pad_start", "pad_view", "pad_ls", "pad_rs";
//   - a trigger pulled past half is "pad_lt" or "pad_rt", once;
//   - the left stick and the D-pad are one of eight directions, "pad_up",
//     "pad_upright", "pad_right", ... "pad_upleft": when it is taken, and
//     again and again while it is kept, as a key kept down repeats;
//   - the right stick the same, as "pad2_up", ... "pad2_upleft".
class Pad {
   public:
    enum class Button { A,
                        B,
                        X,
                        Y,
                        Lb,
                        Rb,
                        Start,
                        View,
                        Ls,
                        Rs,
                        Up,
                        Down,
                        Left,
                        Right,
                        Count };
    enum class Axis { LeftX,
                      LeftY,
                      RightX,
                      RightY,
                      Lt,
                      Rt,
                      Count };

    double reach = 0.5;         // How far a stick or a trigger must go.
    double repeatAfter = 0.35;  // Seconds until a direction kept repeats,
    double repeatEvery = 0.12;  // and between two repeats after that.

    // A button went down or up; an axis is at [value] now (-1 to 1, down
    // and right above 0; 0 to 1 for a trigger). Time passed. Each gives
    // the names of the keys that makes.
    std::vector<std::string> button(Button button, bool down);
    std::vector<std::string> axis(Axis axis, double value);
    std::vector<std::string> tick(double seconds);

   private:
    struct Stick {
        int direction = -1;  // 0 is up, then clockwise to 7; -1 is none.
        double time = 0;     // Since it was taken, or since the last repeat.
        bool repeating = false;
    };
    static int directionOf(double x, double y, double reach);
    void turn(Stick &stick, int direction, const char *prefix, std::vector<std::string> &out);
    void left(std::vector<std::string> &out);

    bool down_[static_cast<int>(Button::Count)] = {};
    double axes_[static_cast<int>(Axis::Count)] = {};
    bool pulled_[2] = {};
    Stick left_;
    Stick right_;
};

}  // namespace lucerna
