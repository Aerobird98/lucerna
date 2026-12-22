// What the program can be run to do, each a mode of its own: every one
// gives the code the program ends with.
#pragma once

#include "options.hpp"

namespace lucerna {

// lucerna pack, fuse, check (commands.cpp).
int pack(int argc, char **argv);
int fuse(int argc, char **argv);
int check(int argc, char **argv);
// lucerna [game] --text.
int text(const Options &options);
// lucerna [game]: the game in its window (play.cpp); in a program built
// with no window only a word that there is none (windowless.cpp).
int play(const Options &options);
#ifdef LUCERNA_DAP
// For an editor: its debugger (--dap), and the tests of files (--test).
bool backForEditor(void *);
int debugForEditor();
int test(char **files, int count);
#endif

}  // namespace lucerna
