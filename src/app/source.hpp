// Where a game is read from: a folder, a package, the package fused to
// the program, or the engine's own screen of games.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "../script/script.hpp"
#include "files.hpp"
#include "options.hpp"

namespace lucerna {

// What the game is read from, once the arguments are known: its reader,
// its main script as the reader names it, and the name of the game (the
// folder its own files are kept in is called after it).
struct Source {
    Reader read;
    std::filesystem::path main;
    std::string name;
    bool launcher = false;         // The engine's own screen of games.
    std::string refusal;           // Why the game is not run, if it is not.
    std::filesystem::path folder;  // A game read from a folder: watched for changes.
};

// Files of the folder of a game, or, where it has none of that name, of the one that it
// says is its base (PackageInfo), and so on.
Reader folderReader(const std::filesystem::path &folder);
// The source's reader as the script reads: by paths.
Script::FileReader scriptReader(Reader read);
// The time of the newest script under a folder.
std::filesystem::file_time_type newestScript(const std::filesystem::path &folder);
// Where a user puts games for the launcher. Empty if there is none.
std::filesystem::path gamesFolder();
// The game of a file (a package, or a main.nox), and the engine's own
// screen of games.
bool fromFile(const std::filesystem::path &file, Source &source, std::string &error);
Source launcher();
// The games there are to choose from, for the launcher.
std::vector<Script::GameFile> gamesThere();
// The source of the game the options name; false with the reason written
// to standard error.
bool findSource(const Options &options, bool named, Source &source);

}  // namespace lucerna
