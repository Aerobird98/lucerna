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
// A program with a window reads and finds its files through SDL on
// every system; one built without SDL (LUCERNA_TEXT_ONLY) does the same
// with the standard library, in the same places.
Reader diskReader();

// The file of the program that runs; empty where there is no telling.
std::filesystem::path ownProgram();

// The user's folder of that name among the engine's own (a game's files,
// the games to choose from), made if it is not there; empty if there is no
// such place. On Android it is in the app's own storage.
std::filesystem::path userFolder(const std::string &name);
// On Android, the app's folder that a computer sees over a cable; empty
// elsewhere.
std::filesystem::path sharedFolder();

// The program's console reads and writes UTF-8 from here on (a Windows
// console has a code page of its own otherwise; elsewhere it is so).
void consoleInUtf8();
// Whether a person reads and types at a terminal (both ends are one), and
// whether that terminal shows styles: it takes their codes, and NO_COLOR
// is not set (https://no-color.org).
bool consoleTyped();
bool consoleStyled();

#if !defined(LUCERNA_TEXT_ONLY)
// A stream over bytes read, for SDL's loaders; [bytes] must outlive it.
SDL_IOStream *streamOf(const std::string &bytes);
#endif

}  // namespace lucerna
