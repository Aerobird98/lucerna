// Where the files of a game come from. Everything the game is made of (its
// scripts, pictures and sounds) is read through one Reader, so that what
// stands behind it (a folder, or a package: pack.hpp) is the same for all
// of them.
#pragma once

#include <filesystem>
#include <functional>
#include <string>

struct SDL_IOStream;

namespace lucerna {

// Reads the whole file of a name into [out]; false if there is none.
using Reader = std::function<bool(const std::string &name, std::string &out)>;

// Files of the disk, and on Android of the package (SDL_LoadFile).
Reader diskReader();

// The file of the program that runs; empty where there is no telling.
std::filesystem::path ownProgram();

// A stream over bytes read, for SDL's loaders; [bytes] must outlive it.
SDL_IOStream *streamOf(const std::string &bytes);

}  // namespace lucerna
