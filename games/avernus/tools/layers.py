#!/usr/bin/env python3
"""Checks which module of Avernus imports which: the layers of the game.

    python3 games/avernus/tools/layers.py

The game's own modules (the rules and the content) know nothing of how the
game is shown, heard or kept: they import none of the outputs. The outputs
and the inputs read the game, and main.nox, backdrop.nox, sim.nox and session.nox
put the two together (the Ports and Adapters pattern). main.nox and screens.nox play a
game through its session (PLAYERS): they import nothing of the game and read none of its
fields, nor the session's own (`.game`, `.known`). An output that already
shows only the game's world (READERS) imports nothing of the game at all. A module in no list
here fails the check, so a new one is given its place.

DEBTS are the imports that still break the rule, each with the step of the
plan that ends it. The check fails on any other, and on a debt that is no
longer there, so the list stays true as it shrinks.
"""
import os, re, sys

GAME = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# The game itself: content and rules.
CORE = {"english", "actions", "autopilot", "deeds", "effects", "events", "invariants", "items", "level", "lights", "log", "machines",
        "magic", "monsters", "moves", "numbers", "percept", "play", "rooms", "rules", "runics", "stats", "tactics", "terrain", "texts", "hungarian"}
# What shows the game, sounds it or keeps it, and the engine's modules for those.
OUTPUTS = {"palette", "looks", "view", "prose", "ui", "sights", "sounds", "saver", "settings", "screen", "sound", "store"}
# What turns a press into a command.
INPUTS = {"bindings"}
# What puts the game and its outputs together.
COMPOSITION = {"main", "screens", "backdrop", "sim", "session", "text", "telling"}
# What plays a game through its session (session.nox): it imports nothing
# of the game either.
PLAYERS = {"main", "screens", "text", "telling"}

ALLOWED = {
    ("lights", "palette"): "the colours of the lights are content",
}
# What shows only the world: it imports nothing of the game but its numbers
# and its texts.
READERS = {"view", "sights", "prose", "ui"}
PLAIN = {"rules", "texts", "english", "hungarian"}
DEBTS = {}


def main():
    faults, found = [], set()
    for name in sorted(os.listdir(GAME)):
        if not name.endswith(".nox") or name.endswith("_test.nox"):
            continue
        module = name[:-4]
        if module not in CORE | OUTPUTS | INPUTS | COMPOSITION:
            faults.append("%s is in no layer: give it its place in tools/layers.py" % name)
            continue
        source = open(os.path.join(GAME, name), encoding="utf-8").read()
        if module in READERS:
            for other in re.findall(r"^import (\w+)", source, re.M):
                if other in CORE - PLAIN:
                    faults.append("%s imports %s: it shows the world, and reads nothing of the game" % (name, other))
        if module in PLAYERS:
            for other in re.findall(r"^import (\w+)", source, re.M):
                if other not in CORE - PLAIN:
                    continue
                found.add((module, other))
                if (module, other) not in DEBTS:
                    faults.append("%s imports %s: it plays the game through its session" % (name, other))
            # Nor does it reach through the session for the game or for what
            # the hero knows of it: the session says how the game stands.
            for number, line in enumerate(source.split("\n"), 1):
                reached = re.search(r"\bcurrent\.(game|known)\b", line.split("//")[0])
                if reached:
                    faults.append("%s:%d reaches for the session's .%s: it asks the session (Session.state and its like)" % (name, number, reached.group(1)))
        if module not in CORE:
            continue
        for other in re.findall(r"^import (\w+)", source, re.M):
            pair = (module, other)
            if other not in OUTPUTS | INPUTS or pair in ALLOWED:
                continue
            found.add(pair)
            if pair not in DEBTS:
                faults.append("%s imports %s: the game knows none of its outputs" % (name, other))
    for pair, step in sorted(DEBTS.items()):
        if pair not in found:
            faults.append("%s.nox no longer imports %s: take it off DEBTS in tools/layers.py" % pair)
    for fault in faults:
        print(fault)
    print("%d modules of the game, %d debts, %d faults" % (len(CORE), len(DEBTS), len(faults)))
    sys.exit(1 if faults else 0)


if __name__ == "__main__":
    main()
