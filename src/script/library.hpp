// The engine's own Nox modules (lib/*.nox), built into the program: a
// game's `import turn;` finds lib/turn.nox when the game has no turn.nox
// of its own.
#pragma once

namespace lucerna {

struct LibraryModule {
    const char *name;
    const char *source;
};

// Ends with a module whose name is null.
extern const LibraryModule kLibrary[];

}  // namespace lucerna
