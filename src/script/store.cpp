#include "script.hpp"

#include <fstream>

#include "nox.h"

namespace lucerna {

// The store module: a few files of the game's own, such as a saved game,
// in a folder of the user's that the engine picks. A name is letters,
// digits, '_', '-' and '.', so it stays in that folder.

namespace {

std::optional<std::filesystem::path> storePath(NoxVM *vm, const std::filesystem::path &dir) {
    size_t length = 0;
    const char *text = nox_check_string(vm, 1, &length);
    if (nox_has_error(vm)) return std::nullopt;
    std::string name(text, length);
    bool ok = !name.empty() && name.size() <= 64 && name[0] != '.';
    for (char c : name) {
        ok = ok && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.');
    }
    if (!ok) {
        nox_error_kind(vm, "argument", "a stored file's name is letters, digits, '_', '-' and '.', not \"%s\"",
                       name.c_str());
        return std::nullopt;
    }
    if (dir.empty()) {
        nox_error_kind(vm, "io", "this game has no place to store files");
        return std::nullopt;
    }
    return dir / name;
}

}  // namespace

// store.write(name, text): true if it was written.
int Script::storeWrite(NoxVM *vm, int) {
    std::optional<std::filesystem::path> path = storePath(vm, of(vm).storeDir_);
    size_t length = 0;
    const char *text = nox_check_string(vm, 2, &length);
    if (!path || nox_has_error(vm)) return 0;
    std::error_code error;
    std::filesystem::create_directories(path->parent_path(), error);
    // Written beside it first, so that a crash never leaves half a file.
    std::filesystem::path temporary = *path;
    temporary += ".new";
    bool ok = false;
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        ok = static_cast<bool>(file.write(text, static_cast<std::streamsize>(length)));
    }
    if (ok) {
        std::filesystem::rename(temporary, *path, error);
        ok = !error;
    }
    nox_push_bool(vm, ok);
    return 1;
}

// store.read(name): the text, or nil if there is no such file.
int Script::storeRead(NoxVM *vm, int) {
    std::optional<std::filesystem::path> path = storePath(vm, of(vm).storeDir_);
    if (!path) return 0;
    std::string text;
    if (!readFile(*path, text)) return 0;
    nox_push_lstring(vm, text.data(), text.size());
    return 1;
}

// store.remove(name): true if there was such a file.
int Script::storeRemove(NoxVM *vm, int) {
    std::optional<std::filesystem::path> path = storePath(vm, of(vm).storeDir_);
    if (!path) return 0;
    std::error_code error;
    nox_push_bool(vm, std::filesystem::remove(*path, error));
    return 1;
}

void Script::openStore() {
    static const NoxFunction functions[] = {
        {"write", storeWrite, 2, 2},
        {"read", storeRead, 1, 1},
        {"remove", storeRemove, 1, 1},
        {nullptr, nullptr, 0, 0},
    };
    nox_new_library(vm_, "store", functions);
    nox_register_module(vm_, "store");
}

}  // namespace lucerna
