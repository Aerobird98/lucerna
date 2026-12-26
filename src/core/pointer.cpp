#include "pointer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <utility>

namespace lucerna {

namespace {

// How much farther apart two fingers are to go for a turn of the wheel, and
// how far apart they are at the least, in cells, to tell it.
constexpr double kTurn = 1.3;
constexpr double kApart = 2;

PointerEvent event(PointerEvent::Kind kind, int x = 0, int y = 0, int fromX = 0, int fromY = 0,
                   const std::string &button = "") {
    return PointerEvent{kind, x, y, fromX, fromY, button};
}

}  // namespace

void Pointer::hover(Cell cell, std::vector<PointerEvent> &out) {
    if (cell == over_) return;
    over_ = cell;
    if (!cell) {
        out.push_back(event(PointerEvent::Kind::Leave));
        // Off the grid, a press is over.
        state_ = State::Up;
        return;
    }
    out.push_back(event(PointerEvent::Kind::Hover, cell->first, cell->second));
    if (state_ == State::Pressed && !near(cell)) state_ = State::Dragging;
    if (state_ != State::Dragging) return;
    // Back near the cell it went down on, it goes nowhere: to that cell.
    auto [x, y] = near(cell) ? pressed_ : *cell;
    out.push_back(event(PointerEvent::Kind::Dragging, x, y, pressed_.first, pressed_.second));
}

bool Pointer::near(const Cell &cell) const {
    return cell && std::abs(cell->first - pressed_.first) <= slop && std::abs(cell->second - pressed_.second) <= slop;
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
        if (state_ == State::Pressed && near(cell)) {
            out.push_back(event(PointerEvent::Kind::Click, pressed_.first, pressed_.second, 0, 0, button));
        } else if (state_ == State::Dragging && cell && !near(cell)) {
            out.push_back(event(PointerEvent::Kind::Drag, cell->first, cell->second, pressed_.first, pressed_.second));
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

double Fingers::apart() const {
    if (down_.size() != 2) return 0;
    const auto &[x, y] = down_.begin()->second;
    const auto &[toX, toY] = down_.rbegin()->second;
    return std::max(kApart, std::hypot(toX - x, toY - y));
}

void Fingers::down(std::uint64_t finger, double x, double y) {
    down_[finger] = {x, y};
    if (down_.size() == 2) two_ = true;
    from_ = apart();
}

Fingers::Done Fingers::move(std::uint64_t finger, double x, double y) {
    Done done;
    auto found = down_.find(finger);
    if (found == down_.end()) return done;
    auto [fromX, fromY] = std::exchange(found->second, {x, y});
    if (down_.size() != 2) return done;
    // The middle between them goes half as far as one of them.
    done.x = (x - fromX) / 2;
    done.y = (y - fromY) / 2;
    for (double now = apart(); now >= from_ * kTurn; from_ *= kTurn) done.nearer++;
    for (double now = apart(); now <= from_ / kTurn; from_ /= kTurn) done.nearer--;
    return done;
}

void Fingers::up(std::uint64_t finger) {
    down_.erase(finger);
    if (down_.empty()) two_ = false;
    from_ = apart();
}

Hands::Done Hands::move(const Place &place, bool finger) {
    if (finger && fingers_.two()) return {};
    Done done{pointer_.move(place.cell)};
    // A finger's drag is a swipe, and it takes two to slide.
    if (finger || !slides || !pointer_.dragging()) return done;
    // What slides is no drag.
    std::erase_if(done.events, [](const PointerEvent &one) { return one.kind == PointerEvent::Kind::Dragging; });
    done.x = place.x - std::exchange(fromX_, place.x);
    done.y = place.y - std::exchange(fromY_, place.y);
    return done;
}

Hands::Done Hands::leave() { return {pointer_.move(std::nullopt)}; }

Hands::Done Hands::down(const Place &place, const std::string &button, bool finger) {
    if (finger && fingers_.two()) return {};
    if (!finger && button == "left") {
        fromX_ = place.x;
        fromY_ = place.y;
    }
    return {pointer_.down(place.cell, button)};
}

Hands::Done Hands::up(const Place &place, const std::string &button, bool finger) {
    if (!finger && button == "left" && slides && pointer_.dragging()) pointer_.drop();
    return {pointer_.up(place.cell, button, finger)};
}

Hands::Done Hands::wheel(double turns) {
    turned_ += turns;
    double whole = std::trunc(turned_);
    turned_ -= whole;
    Done done;
    done.nearer = static_cast<int>(whole);
    return done;
}

Hands::Done Hands::touch(std::uint64_t finger, const Place &place) {
    fingers_.down(finger, place.x, place.y);
    return fingers_.two() ? leave() : Done{};
}

Hands::Done Hands::stroke(std::uint64_t finger, const Place &place) {
    Fingers::Done done = fingers_.move(finger, place.x, place.y);
    return {{}, done.x, done.y, done.nearer};
}

}  // namespace lucerna
