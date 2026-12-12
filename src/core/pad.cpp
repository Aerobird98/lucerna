#include "pad.hpp"

#include <cmath>

namespace lucerna {

namespace {

const char *const kButtons[] = {"pad_a", "pad_b", "pad_x", "pad_y", "pad_lb",
                                "pad_rb", "pad_start", "pad_view", "pad_ls", "pad_rs"};
const char *const kDirections[] = {"up", "upright", "right", "downright", "down", "downleft", "left", "upleft"};
const double kPi = 3.14159265358979323846;

}  // namespace

// The eighth of the circle the stick points into, if it is out far enough.
int Pad::directionOf(double x, double y, double reach) {
    if (x * x + y * y < reach * reach) return -1;
    double turns = std::atan2(x, -y) / (2 * kPi);  // 0 is up, clockwise.
    int eighth = static_cast<int>(std::floor(turns * 8 + 0.5));
    return ((eighth % 8) + 8) % 8;
}

void Pad::turn(Stick &stick, int direction, const char *prefix, std::vector<std::string> &out) {
    if (direction == stick.direction) return;
    stick.direction = direction;
    stick.time = 0;
    stick.repeating = false;
    if (direction >= 0) out.push_back(std::string(prefix) + kDirections[direction]);
}

// The D-pad if any of it is down, the left stick otherwise.
void Pad::left(std::vector<std::string> &out) {
    auto is = [&](Button b) { return down_[static_cast<int>(b)] ? 1 : 0; };
    int x = is(Button::Right) - is(Button::Left);
    int y = is(Button::Down) - is(Button::Up);
    int direction = x != 0 || y != 0 ? directionOf(x, y, 0.5)
                                     : directionOf(axes_[static_cast<int>(Axis::LeftX)],
                                                   axes_[static_cast<int>(Axis::LeftY)], reach);
    turn(left_, direction, "pad_", out);
}

std::vector<std::string> Pad::button(Button button, bool down) {
    std::vector<std::string> out;
    int i = static_cast<int>(button);
    if (i < 0 || i >= static_cast<int>(Button::Count) || down_[i] == down) return out;
    down_[i] = down;
    if (button >= Button::Up) {
        left(out);
    } else if (down) {
        out.emplace_back(kButtons[i]);
    }
    return out;
}

std::vector<std::string> Pad::axis(Axis axis, double value) {
    std::vector<std::string> out;
    int i = static_cast<int>(axis);
    if (i < 0 || i >= static_cast<int>(Axis::Count)) return out;
    axes_[i] = value;
    if (axis == Axis::Lt || axis == Axis::Rt) {
        // Pulled past the reach it is a key; let go to half of that, it
        // can be pulled again.
        bool &pulled = pulled_[axis == Axis::Lt ? 0 : 1];
        if (!pulled && value >= reach) {
            pulled = true;
            out.emplace_back(axis == Axis::Lt ? "pad_lt" : "pad_rt");
        } else if (pulled && value < reach / 2) {
            pulled = false;
        }
    } else if (axis == Axis::LeftX || axis == Axis::LeftY) {
        left(out);
    } else {
        turn(right_, directionOf(axes_[static_cast<int>(Axis::RightX)], axes_[static_cast<int>(Axis::RightY)], reach),
             "pad2_", out);
    }
    return out;
}

std::vector<std::string> Pad::tick(double seconds) {
    std::vector<std::string> out;
    auto repeat = [&](Stick &stick, const char *prefix) {
        if (stick.direction < 0) return;
        stick.time += seconds;
        double wait = stick.repeating ? repeatEvery : repeatAfter;
        if (stick.time < wait) return;
        stick.time = 0;
        stick.repeating = true;
        out.push_back(std::string(prefix) + kDirections[stick.direction]);
    };
    repeat(left_, "pad_");
    repeat(right_, "pad2_");
    return out;
}

}  // namespace lucerna
