// The keys and the controllers of SDL by the names of the engine (input.hpp).
#include <SDL3/SDL.h>

#include <cctype>
#include <optional>
#include <string>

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
std::optional<Pad::Button> padButton(Uint8 button) {
    switch (button) {
        case SDL_GAMEPAD_BUTTON_SOUTH:
            return Pad::Button::A;
        case SDL_GAMEPAD_BUTTON_EAST:
            return Pad::Button::B;
        case SDL_GAMEPAD_BUTTON_WEST:
            return Pad::Button::X;
        case SDL_GAMEPAD_BUTTON_NORTH:
            return Pad::Button::Y;
        case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
            return Pad::Button::Lb;
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
            return Pad::Button::Rb;
        case SDL_GAMEPAD_BUTTON_START:
            return Pad::Button::Start;
        case SDL_GAMEPAD_BUTTON_BACK:
            return Pad::Button::View;
        case SDL_GAMEPAD_BUTTON_LEFT_STICK:
            return Pad::Button::Ls;
        case SDL_GAMEPAD_BUTTON_RIGHT_STICK:
            return Pad::Button::Rs;
        case SDL_GAMEPAD_BUTTON_DPAD_UP:
            return Pad::Button::Up;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
            return Pad::Button::Down;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
            return Pad::Button::Left;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
            return Pad::Button::Right;
        default:
            return std::nullopt;
    }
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

std::optional<Pad::Axis> padAxis(Uint8 axis) {
    switch (axis) {
        case SDL_GAMEPAD_AXIS_LEFTX:
            return Pad::Axis::LeftX;
        case SDL_GAMEPAD_AXIS_LEFTY:
            return Pad::Axis::LeftY;
        case SDL_GAMEPAD_AXIS_RIGHTX:
            return Pad::Axis::RightX;
        case SDL_GAMEPAD_AXIS_RIGHTY:
            return Pad::Axis::RightY;
        case SDL_GAMEPAD_AXIS_LEFT_TRIGGER:
            return Pad::Axis::Lt;
        case SDL_GAMEPAD_AXIS_RIGHT_TRIGGER:
            return Pad::Axis::Rt;
        default:
            return std::nullopt;
    }
}

}  // namespace lucerna
