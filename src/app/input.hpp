// What SDL tells of keys and controllers, by the names the scripts and
// the tape know them by.
#pragma once

#include <SDL3/SDL.h>

#include <optional>
#include <string>

#include "../core/pad.hpp"
#include "../script/script.hpp"

namespace lucerna {

bool isModifier(SDL_Keycode key);
std::string keyName(std::string name);
std::string keyName(const SDL_KeyboardEvent &event);
Keys keysLaidOut();
std::optional<Pad::Button> padButton(Uint8 button);
const char *padKind(SDL_JoystickID which);
std::optional<Pad::Axis> padAxis(Uint8 axis);

}  // namespace lucerna
