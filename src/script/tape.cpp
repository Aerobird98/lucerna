#include "tape.hpp"

#include <cstdio>
#include <sstream>

#include "core/number.hpp"
#include "core/pointer.hpp"
#include "script.hpp"

namespace lucerna {

namespace tape {

namespace {

// A word and whole numbers after it.
template <typename... Numbers>
std::string words(std::string word, Numbers... numbers) {
    ((word += " " + std::to_string(numbers)), ...);
    return word;
}

}  // namespace

std::string key(std::string_view name) { return "key " + std::string(name); }

std::string down(std::string_view name) { return "down " + std::string(name); }

std::string up(std::string_view name) { return "up " + std::string(name); }

std::string click(int x, int y, std::string_view button) { return words("click", x, y) + " " + std::string(button); }

std::string hover(int x, int y) { return words("hover", x, y); }

std::string leave() { return "leave"; }

std::string hold(int x, int y) { return words("hold", x, y); }

std::string dragging(int fromX, int fromY, int x, int y) { return words("dragging", fromX, fromY, x, y); }

std::string drag(int fromX, int fromY, int x, int y) { return words("drag", fromX, fromY, x, y); }

std::string slide(double x, double y) {
    char text[64];
    std::snprintf(text, sizeof text, "slide %.3f %.3f", x, y);
    return text;
}

std::string display(const Display &display) {
    char density[32];
    std::snprintf(density, sizeof density, "%.17g", display.density);
    return words("display", display.width, display.height) + " " + density + " " + (display.touch ? "1" : "0") + " " +
           (display.platform.empty() ? "-" : display.platform);
}

std::string keys(const Keys &keys) {
    std::string line = "keys";
    for (const auto &[place, name] : keys) line += " " + place + " " + name;
    return line;
}

std::string frame(double seconds) {
    char text[32];
    std::snprintf(text, sizeof text, "%.4f", seconds);
    return std::string("frame ") + text;
}

std::string reload() { return "reload"; }

std::string restart() { return "restart"; }

std::string away() { return "away"; }

std::string pointer(const PointerEvent &e) {
    switch (e.kind) {
        case PointerEvent::Kind::Hover:
            return hover(e.x, e.y);
        case PointerEvent::Kind::Leave:
            return leave();
        case PointerEvent::Kind::Click:
            return click(e.x, e.y, e.button);
        case PointerEvent::Kind::Hold:
            return hold(e.x, e.y);
        case PointerEvent::Kind::Dragging:
            return dragging(e.fromX, e.fromY, e.x, e.y);
        case PointerEvent::Kind::Drag:
            return drag(e.fromX, e.fromY, e.x, e.y);
    }
    return {};
}

std::string line(std::string_view text) { return "line " + std::string(text); }
std::string end() { return "end"; }

std::optional<std::string> heard(std::string_view line) {
    if (!line.starts_with("line ")) return std::nullopt;
    return std::string(line.substr(5));
}

bool feed(Script &script, std::string_view line) {
    std::istringstream words{std::string(line)};
    std::string word;
    if (!(words >> word)) return false;
    int x = 0;
    int y = 0;
    if (word == "key") {
        std::string name;
        if (!(words >> name)) return false;
        script.key(name);
    } else if (word == "down" || word == "up") {
        std::string name;
        if (!(words >> name)) return false;
        script.setDown(name, word == "down");
    } else if (word == "click") {
        std::string button;
        if (!(words >> x >> y >> button)) return false;
        script.click(x, y, button);
    } else if (word == "hover") {
        if (!(words >> x >> y)) return false;
        script.hover(x, y);
    } else if (word == "leave") {
        script.leave();
    } else if (word == "hold") {
        if (!(words >> x >> y)) return false;
        script.hold(x, y);
    } else if (word == "dragging" || word == "drag") {
        int toX = 0;
        int toY = 0;
        if (!(words >> x >> y >> toX >> toY)) return false;
        if (word == "drag") {
            script.drag(x, y, toX, toY);
        } else {
            script.dragging(x, y, toX, toY);
        }
    } else if (word == "slide") {
        double byX = 0;
        double byY = 0;
        if (!(words >> byX >> byY)) return false;
        script.slide(byX, byY);
    } else if (word == "display") {
        Display display;
        int touch = 0;
        if (!(words >> display.width >> display.height >> display.density >> touch >> display.platform)) return false;
        display.touch = touch != 0;
        if (display.platform == "-") display.platform.clear();
        script.setDisplay(display);
    } else if (word == "keys") {
        Keys keys;
        std::string place;
        std::string name;
        while (words >> place) {
            if (!(words >> name)) return false;
            keys[place] = name;
        }
        script.setKeys(keys);
    } else if (word == "frame") {
        double seconds = 0;
        if (!(words >> seconds)) return false;
        script.update(seconds);
        script.draw();
    } else if (word == "reload") {
        script.reload();
    } else if (word == "restart") {
        script.restart();
    } else if (word == "away") {
        script.closing();  // What it returns is for a reload; this one goes on.
    } else {
        return false;
    }
    return true;
}

bool isFrame(std::string_view line) {
    return line.starts_with("frame ") && line.find(' ', 6) == std::string_view::npos;
}

std::string times(const std::string &line, std::size_t count) {
    return count > 1 ? line + " x" + std::to_string(count) : line;
}

Run run(std::string_view line) {
    std::size_t times = line.rfind(" x");
    if (times == std::string_view::npos || !isFrame(line.substr(0, times))) return {line};
    std::optional<std::size_t> count = numberIn<std::size_t>(line.substr(times + 2));
    if (!count || *count == 0) return {line};
    // A line ends without its \r, so the frame of a run does too.
    std::string_view frame = line.substr(0, times);
    while (!frame.empty() && frame.back() == '\r') frame.remove_suffix(1);
    return {frame, *count};
}

}  // namespace tape

}  // namespace lucerna
