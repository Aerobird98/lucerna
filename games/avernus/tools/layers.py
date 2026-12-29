#!/usr/bin/env python3
"""Checks which module of Avernus imports which: the layers of the game.

    python3 games/avernus/tools/layers.py

A module's folder is its layer. The game's own modules (`core`: the rules
and the content, and `languages`: its words) know nothing of how the game
is shown, heard or kept: they import none of `outputs`, `inputs` or `play`.
The outputs and the inputs read the game, and `play` with main.nox and
text.nox puts the two together (the Ports and Adapters pattern). A module
at the top of the game other than those two fails the check, so a new one
is given its place.

Two rules are finer than a folder. What plays a game through its session
(PLAYERS) imports nothing of the game and reads none of the session's own
fields (`.game`, `.known`). An output that shows only the game's world
(READERS) imports nothing of the game at all but its numbers and its texts
(PLAIN).

DEBTS are the imports that still break a rule, each with the step of the
plan that ends it. The check fails on any other, and on a debt that is no
longer there, so the list stays true as it shrinks.
"""
import os, re, sys

GAME = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# The game itself, and what shows it, turns a press into a command, and
# puts them together.
GAME_ITSELF = {"core", "languages"}
AROUND = {"outputs", "inputs", "play"}
TOP = {"main", "text"}
PLAYERS = {"main", "text", "screens", "pointing", "words"}
READERS = {"tiles", "voxels", "views", "eye", "edge", "forms", "beside", "figures", "looks", "happens", "moments", "poses", "wounds", "passing", "sights", "prose", "layout", "widgets", "side", "wording", "ui"}
PLAIN = {"rules", "texts"}
ALLOWED = {
    ("lights", "palette"): "the colours of the lights are content",
}
DEBTS = {}


def modules():
    """Every module of the game: (layer, name, source); the layer of main and text is ""."""
    for layer in [""] + sorted(GAME_ITSELF | AROUND):
        for name in sorted(os.listdir(os.path.join(GAME, layer))):
            if name.endswith(".nox"):
                yield layer, name[:-4], open(os.path.join(GAME, layer, name), encoding="utf-8").read()


def main():
    faults, found, count = [], set(), 0
    for layer, module, source in modules():
        name = module + ".nox"
        if layer == "" and module not in TOP:
            faults.append("%s is in no layer: give it its folder" % name)
            continue
        count += layer in GAME_ITSELF
        # What it imports of the game: (folder, module).
        imports = re.findall(r"^import (\w+)\.(\w+)", source, re.M)
        ofGame = [other for folder, other in imports if folder == "core" and other not in PLAIN]
        if module in READERS:
            for other in ofGame:
                faults.append("%s imports %s: it shows the world, and reads nothing of the game" % (name, other))
        if module in PLAYERS:
            for other in ofGame:
                found.add((module, other))
                if (module, other) not in DEBTS:
                    faults.append("%s imports %s: it plays the game through its session" % (name, other))
            # Nor does it reach through the session for the game or for what
            # the hero knows of it: the session says how the game stands.
            for number, line in enumerate(source.split("\n"), 1):
                reached = re.search(r"\bcurrent\.(game|known)\b", line.split("//")[0])
                if reached:
                    faults.append("%s:%d reaches for the session's .%s: it asks the session (Session.state and its like)" % (name, number, reached.group(1)))
        if layer not in GAME_ITSELF:
            continue
        for folder, other in imports:
            pair = (module, other)
            if folder not in AROUND or pair in ALLOWED:
                continue
            found.add(pair)
            if pair not in DEBTS:
                faults.append("%s imports %s: the game knows none of its outputs" % (name, other))
    for pair, step in sorted(DEBTS.items()):
        if pair not in found:
            faults.append("%s.nox no longer imports %s: take it off DEBTS in tools/layers.py" % pair)
    for fault in faults:
        print(fault)
    print("%d modules of the game, %d debts, %d faults" % (count, len(DEBTS), len(faults)))
    sys.exit(1 if faults else 0)


if __name__ == "__main__":
    main()
