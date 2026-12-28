#include "args.hpp"
#include "nox.h"
#include "script.hpp"

namespace lucerna {

// The games module: the games there are beside this one, for a script
// that offers them (the engine's own launcher does). The host finds them
// and runs the one asked for.
struct Script::Games {
    // games.list(): a list of [name, file], a name to show and what to give
    // games.run.
    static int list(NoxVM *vm, int) {
        Script &script = of(vm);
        nox_new_list(vm);
        if (!script.lister_) return 1;
        for (const GameFile &game : script.lister_()) {
            nox_new_map(vm);
            setField(vm, "name", game.name);
            setField(vm, "file", game.file);
            nox_append(vm, -2);
        }
        return 1;
    }

    // games.run(file): this game ends once the frame is over, and that one
    // begins.
    static int run(NoxVM *vm, int) {
        of(vm).run_ = textArg(vm, 1);
        return 0;
    }

    // games.folder(): where a user puts games for the list, or nil.
    static int folder(NoxVM *vm, int) {
        const std::string &folder = of(vm).gamesFolder_;
        if (folder.empty()) return 0;
        pushValue(vm, folder);
        return 1;
    }

    // games.add(): asks the user for a package to add to the games (a file
    // dialog of the system); it is in games.list() once chosen. True if there
    // is such a way to ask.
    static int add(NoxVM *vm, int) {
        Script &script = of(vm);
        if (script.adder_) script.adder_();
        pushValue(vm, script.adder_ != nullptr);
        return 1;
    }
};

const NoxFunction Script::kGames[] = {
    {"list", Games::list, 0, 0},
    {"run", Games::run, 1, 1},
    {"folder", Games::folder, 0, 0},
    {"add", Games::add, 0, 0},
    {nullptr, nullptr, 0, 0},
};

}  // namespace lucerna
