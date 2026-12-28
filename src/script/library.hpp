// The engine's own Nox modules (lib/*.nox), built into the program: a
// game's `import turn;` finds lib/turn.nox when the game has no turn.nox
// of its own.
#pragma once

#include <string_view>

namespace lucerna {

struct LibraryModule {
    const char *name;
    const char *source;
};

// Ends with a module whose name is null.
extern const LibraryModule kLibrary[];

// The source of the module of that name; null if there is none.
inline const char *librarySource(std::string_view name) {
    const LibraryModule *module = kLibrary;
    while (module->name != nullptr && name != module->name) module++;
    return module->source;
}

}  // namespace lucerna
