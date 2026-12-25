#include "../core/disk.hpp"
#include "args.hpp"
#include "nox.h"
#include "script.hpp"

namespace lucerna {

// The store module: a few files of the game's own, such as a saved game,
// in a folder of the user's that the engine picks.
struct Script::Store {
    // The file the first argument names: letters, digits, '_', '-' and '.', so
    // that it stays in that folder. Nothing, with the error raised, for any
    // other name.
    static std::optional<std::filesystem::path> file(NoxVM *vm) {
        std::string name(textArg(vm, 1));
        if (nox_has_error(vm)) return std::nullopt;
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
        const std::filesystem::path &dir = of(vm).storeDir_;
        if (dir.empty()) {
            nox_error_kind(vm, "io", "this game has no place to store files");
            return std::nullopt;
        }
        return dir / name;
    }

    // store.write(name, text): true if it was written.
    static int write(NoxVM *vm, int) {
        std::optional<std::filesystem::path> path = file(vm);
        std::string_view text = textArg(vm, 2);
        if (!path || nox_has_error(vm)) return 0;
        std::error_code error;
        std::filesystem::create_directories(path->parent_path(), error);
        // Written beside it first, so that a crash never leaves half a file.
        std::filesystem::path temporary = *path;
        temporary += ".new";
        bool ok = writeWhole(temporary, text);
        if (ok) {
            std::filesystem::rename(temporary, *path, error);
            ok = !error;
        }
        nox_push_bool(vm, ok);
        return 1;
    }

    // store.read(name): the text, or nil if there is no such file.
    static int read(NoxVM *vm, int) {
        std::optional<std::filesystem::path> path = file(vm);
        if (!path) return 0;
        std::string text;
        if (!readWhole(*path, text)) return 0;
        nox_push_lstring(vm, text.data(), text.size());
        return 1;
    }

    // store.remove(name): true if there was such a file.
    static int remove(NoxVM *vm, int) {
        std::optional<std::filesystem::path> path = file(vm);
        if (!path) return 0;
        std::error_code error;
        nox_push_bool(vm, std::filesystem::remove(*path, error));
        return 1;
    }
};

const NoxFunction Script::kStore[] = {
    {"write", Store::write, 2, 2},
    {"read", Store::read, 1, 1},
    {"remove", Store::remove, 1, 1},
    {nullptr, nullptr, 0, 0},
};

}  // namespace lucerna
