#!/usr/bin/env python3
"""Turns a saved game into a test that plays it again.

    python3 games/avernus/tools/bug.py NAME [SAVED]

SAVED is a game as the game stores it: avernus.save (the game being
played, saved after an error too) or avernus.game.N (a game of the
replays). Left out, it is avernus.save in the game's folder of the user
(SDL's pref path: %APPDATA%\\Lucerna\\avernus on Windows,
~/.local/share/Lucerna/avernus on Linux, ~/Library/Application
Support/Lucerna/avernus on macOS).

It writes games/avernus/tests/bug_NAME_test.nox, whose test plays the game's
actions again with play.again and fails on the error the game met, until
it is fixed. ctest, lucerna --test and the Testing view run it; Debug
Test stops at its breakpoints. What else should hold at the end can be
asserted below the replay.
"""
import json
import os
import re
import sys

GAME = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NAME = re.compile(r"^[a-z][a-z0-9_]*$")
IDENTIFIER = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


def store():
    """The game's folder of the user, as SDL_GetPrefPath names it."""
    if sys.platform == "win32":
        base = os.environ.get("APPDATA", "")
    elif sys.platform == "darwin":
        base = os.path.expanduser("~/Library/Application Support")
    else:
        base = os.environ.get("XDG_DATA_HOME") or os.path.expanduser("~/.local/share")
    return os.path.join(base, "Lucerna", "avernus")


def literal(value):
    """A JSON value as Nox writes it."""
    if value is None:
        return "nil"
    if isinstance(value, bool):
        return "true" if value else "false"
    if isinstance(value, (int, float)):
        return json.dumps(value)
    if isinstance(value, str):
        if "%(" in value:
            raise ValueError("a text with %( in it: %r" % value)
        return json.dumps(value, ensure_ascii=False)
    if isinstance(value, list):
        return "[" + ", ".join(literal(item) for item in value) + "]"
    if isinstance(value, dict):
        if not all(IDENTIFIER.match(key) for key in value):
            raise ValueError("a map whose keys are not names: %r" % value)
        return "[" + ", ".join("%s = %s" % (key, literal(item)) for key, item in value.items()) + "]"
    raise ValueError("not a JSON value: %r" % (value,))


def test(saved, source):
    """The text of the test file for a saved game."""
    lines = [
        "// A game kept to play again (tools/bug.py, from %s): it plays to its" % os.path.basename(source),
        "// last action without an error. Asserts below the replay say what else",
        "// must hold at its end.",
        "import core.play;",
        "import core.rules;",
        "",
        "def VERSION = %s;" % literal(saved["version"]),
        "def SEED = %s;" % literal(saved["seed"]),
        "def START = %s;" % literal(saved.get("start")),
        "def ACTIONS = [",
    ]
    lines += ["  %s," % literal(action) for action in saved["actions"]]
    lines += [
        "];",
        "",
        "fun testPlaysAgain() {",
        "  var game = play.again(SEED, START, ACTIONS);",
        "  // A game of another version may not fit this one: it stops early.",
        "  if VERSION == rules.saves.version {",
        '    assert(game.next == #ACTIONS, "the game stopped at action %(game.next) of %(#ACTIONS)");',
        "  }",
        "}",
    ]
    return "\n".join(lines) + "\n"


def main():
    if len(sys.argv) not in (2, 3) or not NAME.match(sys.argv[1]):
        print(__doc__.strip(), file=sys.stderr)
        print("\nNAME is lower-case letters, digits and _.", file=sys.stderr)
        return 64
    source = sys.argv[2] if len(sys.argv) == 3 else os.path.join(store(), "avernus.save")
    try:
        with open(source, encoding="utf-8") as file:
            saved = json.load(file)
        text = test(saved, source)
    except (OSError, ValueError, KeyError, TypeError) as error:
        print("bug.py: %s: %s" % (source, error), file=sys.stderr)
        return 1
    target = os.path.join(GAME, "tests", "bug_%s_test.nox" % sys.argv[1])
    with open(target, "w", encoding="utf-8", newline="\n") as file:
        file.write(text)
    print("%s: %d actions, version %s" % (os.path.relpath(target), len(saved["actions"]), saved["version"]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
