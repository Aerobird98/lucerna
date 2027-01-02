// A tape: everything a script was given, line by line, so that a run can
// be played again exactly (the game itself is deterministic from it).
#pragma once

#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace lucerna {

class Script;
struct Display;
struct PointerEvent;

// A line of a tape is one call of the script:
//
//   key NAME                 a key (bare NAME too, as tests/engine/scripts/*.keys)
//   down NAME | up NAME      a key goes down, or comes up: for a script that
//                            asks which are held (screen.down)
//   click X Y BUTTON         the mouse or a finger (core/pointer.hpp)
//   hover X Y | leave | hold X Y
//   dragging FROMX FROMY X Y | drag FROMX FROMY X Y
//   slide X Y                what is under the pointer moved, by cells and
//                            parts of them
//   display W H DENSITY TOUCH PLATFORM   where the grid is shown
//   keys [PLACE NAME]...     the keys that are not where a US keyboard has
//                            them (Keys); none of it on a tape is none
//   frame SECONDS            a frame: update(SECONDS), then draw(); the
//                            seconds to 1/10000, live too (see frame())
//   reload                   the scripts loaded again (F5)
//   restart                  the game quit and started anew (Script::restart)
//   line TEXT                a line typed at a terminal (terminal.hear)
//   end                      and the end of what was typed
//   away                     the program put away (another app, on a phone:
//                            it may never come back): the script's close
//                            is called, and the game goes on
namespace tape {

std::string key(std::string_view name);
std::string down(std::string_view name);
std::string up(std::string_view name);
std::string click(int x, int y, std::string_view button);
std::string hover(int x, int y);
std::string leave();
std::string hold(int x, int y);
std::string dragging(int fromX, int fromY, int x, int y);
std::string drag(int fromX, int fromY, int x, int y);
std::string slide(double x, double y);
// What the pointer did (core/pointer.hpp), as the line of it.
std::string pointer(const PointerEvent &event);
std::string display(const Display &display);
std::string keys(const std::map<std::string, std::string> &keys);  // Keys.
// A frame's line. The seconds are rounded to what the line can say, and a
// run feeds the script the line, not the seconds, so that the script gets
// the same number whether it runs or is played again.
std::string frame(double seconds);
std::string reload();
std::string restart();
std::string away();
// Whether a line is a frame as frame() writes it: those in a row are one
// line of a proof. Any other line stays as it is there, so that what is
// read is written back the same.
bool isFrame(std::string_view line);
// A line given so many times in a row, as a proof has them: with ` xCOUNT`
// after it, if it is more than once.
std::string times(const std::string &line, std::size_t count);
// And what times() wrote, read back; a line it did not is there once.
struct Run {
    std::string_view line;
    std::size_t count = 1;
};
Run run(std::string_view line);
// A line typed at a terminal (the game in words), and the end of what
// was typed. These a script asks for itself (terminal.hear), so feed()
// gives none of them: heard() reads them back.
std::string line(std::string_view text);
std::string end();
// The text of a `line` of a tape; nullopt for any other line.
std::optional<std::string> heard(std::string_view line);

// Gives the script one line of a tape. False for a line that is none.
bool feed(Script &script, std::string_view line);

}  // namespace tape

}  // namespace lucerna
