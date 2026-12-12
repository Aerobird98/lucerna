#include "pointer.hpp"

namespace lucerna {

namespace {

PointerEvent event(PointerEvent::Kind kind, int x = 0, int y = 0, int fromX = 0, int fromY = 0,
                   const std::string &button = "") {
    return PointerEvent{kind, x, y, fromX, fromY, button};
}

}  // namespace

void Pointer::hover(Cell cell, std::vector<PointerEvent> &out) {
    if (cell == over_) return;
    Cell before = over_;
    over_ = cell;
    if (!cell) {
        out.push_back(event(PointerEvent::Kind::Leave));
        // Off the grid, a press is over.
        state_ = State::Up;
        return;
    }
    out.push_back(event(PointerEvent::Kind::Hover, cell->first, cell->second));
    if (state_ == State::Up || !before) return;
    state_ = State::Dragging;
    out.push_back(event(PointerEvent::Kind::Drag, cell->first, cell->second, before->first, before->second));
}

std::vector<PointerEvent> Pointer::move(Cell cell) {
    std::vector<PointerEvent> out;
    hover(cell, out);
    return out;
}

std::vector<PointerEvent> Pointer::down(Cell cell, const std::string &button) {
    std::vector<PointerEvent> out;
    // A finger comes down without having moved there first.
    if (state_ == State::Up) hover(cell, out);
    if (!cell) return out;
    if (button != "left") {
        out.push_back(event(PointerEvent::Kind::Click, cell->first, cell->second, 0, 0, button));
        return out;
    }
    state_ = State::Pressed;
    pressed_ = *cell;
    time_ = 0;
    return out;
}

std::vector<PointerEvent> Pointer::up(Cell cell, const std::string &button, bool gone) {
    std::vector<PointerEvent> out;
    if (button == "left") {
        if (state_ == State::Pressed && cell && *cell == pressed_) {
            out.push_back(event(PointerEvent::Kind::Click, cell->first, cell->second, 0, 0, button));
        }
        state_ = State::Up;
    }
    if (gone && over_) {
        over_.reset();
        out.push_back(event(PointerEvent::Kind::Leave));
    }
    return out;
}

std::vector<PointerEvent> Pointer::tick(double seconds) {
    std::vector<PointerEvent> out;
    if (state_ != State::Pressed) return out;
    time_ += seconds;
    if (time_ >= holdSeconds) {
        state_ = State::Held;
        out.push_back(event(PointerEvent::Kind::Hold, pressed_.first, pressed_.second));
    }
    return out;
}

}  // namespace lucerna
