#include "script.hpp"

#include "nox.h"

namespace lucerna {

// The games module: the games there are beside this one, for a script
// that offers them (the engine's own launcher does). The host finds them
// and runs the one asked for.

// games.list(): a list of [name, file], a name to show and what to give
// games.run.
int Script::gamesList(NoxVM *vm, int) {
    Script &script = of(vm);
    nox_new_list(vm);
    if (!script.lister_) return 1;
    for (const GameFile &game : script.lister_()) {
        nox_new_map(vm);
        nox_push_lstring(vm, game.name.data(), game.name.size());
        nox_set_field(vm, -2, "name");
        nox_push_lstring(vm, game.file.data(), game.file.size());
        nox_set_field(vm, -2, "file");
        nox_append(vm, -2);
    }
    return 1;
}

// games.run(file): this game ends once the frame is over, and that one
// begins.
int Script::gamesRun(NoxVM *vm, int) {
    size_t length = 0;
    const char *text = nox_check_string(vm, 1, &length);
    if (nox_has_error(vm)) return 0;
    of(vm).run_.assign(text, length);
    return 0;
}

// games.folder(): where a user puts games for the list, or nil.
int Script::gamesFolder(NoxVM *vm, int) {
    const std::string &folder = of(vm).gamesFolder_;
    if (folder.empty()) {
        nox_push_nil(vm);
    } else {
        nox_push_lstring(vm, folder.data(), folder.size());
    }
    return 1;
}

// games.add(): asks the user for a package to add to the games (a file
// dialog of the system); it is in games.list() once chosen. True if there
// is such a way to ask.
int Script::gamesAdd(NoxVM *vm, int) {
    Script &script = of(vm);
    if (script.adder_) script.adder_();
    nox_push_bool(vm, static_cast<bool>(script.adder_));
    return 1;
}

void Script::openGames() {
    static const NoxFunction functions[] = {
        {"list", gamesList, 0, 0},
        {"run", gamesRun, 1, 1},
        {"folder", gamesFolder, 0, 0},
        {"add", gamesAdd, 0, 0},
        {nullptr, nullptr, 0, 0},
    };
    nox_new_library(vm_, "games", functions);
    nox_register_module(vm_, "games");
}

}  // namespace lucerna
