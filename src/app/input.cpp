// The keys and the controllers of SDL by the names of the engine (input.hpp).
#include <SDL3/SDL.h>

#include <cctype>
#include <optional>
#include <string>
#include <utility>

#include "../core/pad.hpp"
#include "../script/script.hpp"
#include "input.hpp"

namespace lucerna {

bool isModifier(SDL_Keycode key) {
    switch (key) {
        case SDLK_LSHIFT:
        case SDLK_RSHIFT:
        case SDLK_LCTRL:
        case SDLK_RCTRL:
        case SDLK_LALT:
        case SDLK_RALT:
        case SDLK_LGUI:
        case SDLK_RGUI:
        case SDLK_CAPSLOCK:
        case SDLK_MODE:
            return true;
        default:
            return false;
    }
}

// The name a script gets for a key: SDL's name in lower case with spaces
// as underscores ("a", "up", "keypad_8", "f1"), "enter" for Return, and
// "ctrl+", "alt+" and "shift+" in front while those are held.
std::string keyName(std::string name) {
    for (char &c : name) {
        c = c == ' ' ? '_' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return name == "return" ? "enter" : name;
}

std::string keyName(const SDL_KeyboardEvent &event) {
    std::string name = keyName(SDL_GetKeyName(event.key));
    // Android's back button goes back, as escape does.
    if (event.key == SDLK_AC_BACK) name = "escape";
    std::string prefix;
    if (event.mod & SDL_KMOD_CTRL) prefix += "ctrl+";
    if (event.mod & SDL_KMOD_ALT) prefix += "alt+";
    if (event.mod & SDL_KMOD_SHIFT) prefix += "shift+";
    return prefix + name;
}

// The keys of this keyboard that are not where a US keyboard has them
// (Keys): of those that write a letter, a digit or a mark, as the others
// are in one place on every keyboard.
Keys keysLaidOut() {
    Keys keys;
    auto look = [&](int from, int to) {
        for (int code = from; code <= to; code++) {
            auto scancode = static_cast<SDL_Scancode>(code);
            std::string place = keyName(SDL_GetScancodeName(scancode));
            std::string name = keyName(SDL_GetKeyName(SDL_GetKeyFromScancode(scancode, SDL_KMOD_NONE, false)));
            if (!place.empty() && !name.empty() && name != place) keys[place] = name;
        }
    };
    look(SDL_SCANCODE_A, SDL_SCANCODE_0);
    look(SDL_SCANCODE_MINUS, SDL_SCANCODE_SLASH);
    look(SDL_SCANCODE_NONUSBACKSLASH, SDL_SCANCODE_NONUSBACKSLASH);
    return keys;
}

// SDL's buttons and axes of a controller as Pad's, those it has.
// What SDL calls the buttons and the axes, and what the engine does.
template <typename Ours, std::size_t N>
static std::optional<Ours> named(const std::pair<int, Ours> (&names)[N], int theirs) {
    for (const auto &[name, ours] : names) {
        if (name == theirs) return ours;
    }
    return std::nullopt;
}

std::optional<Pad::Button> padButton(Uint8 button) {
    static constexpr std::pair<int, Pad::Button> kButtons[] = {
        {SDL_GAMEPAD_BUTTON_SOUTH, Pad::Button::A},
        {SDL_GAMEPAD_BUTTON_EAST, Pad::Button::B},
        {SDL_GAMEPAD_BUTTON_WEST, Pad::Button::X},
        {SDL_GAMEPAD_BUTTON_NORTH, Pad::Button::Y},
        {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, Pad::Button::Lb},
        {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, Pad::Button::Rb},
        {SDL_GAMEPAD_BUTTON_START, Pad::Button::Start},
        {SDL_GAMEPAD_BUTTON_BACK, Pad::Button::View},
        {SDL_GAMEPAD_BUTTON_LEFT_STICK, Pad::Button::Ls},
        {SDL_GAMEPAD_BUTTON_RIGHT_STICK, Pad::Button::Rs},
        {SDL_GAMEPAD_BUTTON_DPAD_UP, Pad::Button::Up},
        {SDL_GAMEPAD_BUTTON_DPAD_DOWN, Pad::Button::Down},
        {SDL_GAMEPAD_BUTTON_DPAD_LEFT, Pad::Button::Left},
        {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, Pad::Button::Right},
    };
    return named(kButtons, button);
}

std::optional<Pad::Axis> padAxis(Uint8 axis) {
    static constexpr std::pair<int, Pad::Axis> kAxes[] = {
        {SDL_GAMEPAD_AXIS_LEFTX, Pad::Axis::LeftX},
        {SDL_GAMEPAD_AXIS_LEFTY, Pad::Axis::LeftY},
        {SDL_GAMEPAD_AXIS_RIGHTX, Pad::Axis::RightX},
        {SDL_GAMEPAD_AXIS_RIGHTY, Pad::Axis::RightY},
        {SDL_GAMEPAD_AXIS_LEFT_TRIGGER, Pad::Axis::Lt},
        {SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, Pad::Axis::Rt},
    };
    return named(kAxes, axis);
}

// What a controller's buttons are marked with, for a game that shows them:
// the key a controller presses when it is another kind than the last.
const char *padKind(SDL_JoystickID which) {
    switch (SDL_GetGamepadTypeForID(which)) {
        case SDL_GAMEPAD_TYPE_PS3:
        case SDL_GAMEPAD_TYPE_PS4:
        case SDL_GAMEPAD_TYPE_PS5:
            return "pad_kind_playstation";
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
            return "pad_kind_nintendo";
        default:
            return "pad_kind_xbox";
    }
}

}  // namespace lucerna
