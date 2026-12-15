// A game in one file: a zip archive with main.nox at its root, what
// `lucerna pack` makes of a game's folder. Any zip tool can make or open
// one. Knows nothing of SDL or Nox.
//
// A program with a package fused to it (`lucerna fuse`) is the engine's own
// file with the package after it, and after that a tail of 16 bytes: the
// length of the package as 8 bytes, least first, and the word LUCERNA1.
#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace lucerna {

// The name packages go by, with its dot.
inline constexpr const char *kPackageExtension = ".lucerna";

class Package {
   public:
    // The package of the bytes of a zip archive; nullopt and an error if
    // they are none, or hold no main.nox.
    static std::optional<Package> open(std::string bytes, std::string &error);

    // The whole file of a name ("sounds/hit.wav") into [out]; false if the
    // package has none.
    bool read(const std::string &name, std::string &out) const;
    // The names of its files, in the order of the archive.
    std::vector<std::string> names() const;

   private:
    struct State;
    std::shared_ptr<State> state_;
};

// The bytes of a package of files given as [name, bytes], in that order.
// The same files make the same bytes.
bool packFiles(const std::vector<std::pair<std::string, std::string>> &files, std::string &out, std::string &error);

// The files of a game's folder as a package: everything under it but what
// begins with a dot and the folder `tools`, by name. The folder must hold
// main.nox.
bool packFolder(const std::filesystem::path &folder, std::string &out, std::string &error);

// A program with a package after it: the bytes of the engine, then the
// package, then the tail. A program that has one already loses it first.
std::string fused(const std::string &program, const std::string &package);
// The package fused to a program's file; nullopt if it has none.
std::optional<std::string> fusedPackage(const std::filesystem::path &program);

// The whole of a file of the disk; false if it cannot be read.
bool readWhole(const std::filesystem::path &path, std::string &out);
bool writeWhole(const std::filesystem::path &path, const std::string &bytes);

}  // namespace lucerna
