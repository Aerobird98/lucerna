// The file dialogs of the system: a game to add, and where a proof goes.
#pragma once

#include <filesystem>

struct SDL_Window;

namespace lucerna {

// Asks for the packages of games, which are copied into the user's folder
// of games as they are chosen.
void askForGame(SDL_Window *window);
// Asks where a copy of a proof is to be kept.
void askWhereToSave(SDL_Window *window, const std::filesystem::path &proof);

}  // namespace lucerna
