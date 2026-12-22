// The program built with no SDL in it (LUCERNA_TEXT_ONLY) has no window:
// this stands where play.cpp does in the one that has. A game is played
// in words there (--text), and checked, tested and packed.
#include <iostream>

#include "modes.hpp"

namespace lucerna {

int play(const Options &) {
    std::cerr << "This lucerna was built with no window. It plays a game in words: lucerna GAME --text\n";
    return 2;
}

#ifdef LUCERNA_DAP
// There is no game in a window to step back in.
bool backForEditor(void *) { return false; }
#endif

}  // namespace lucerna
