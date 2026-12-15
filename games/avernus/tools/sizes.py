#!/usr/bin/env python3
"""Lays Avernus out on grids of many sizes and looks at what is drawn.

Runs the game with no display, in a copy with sizes.nox put into its
main.nox: on every grid of the list there every screen is drawn once, and
nothing may be written off the grid or over another text. Needs the
engine built.

    python3 games/avernus/tools/sizes.py [--engine build/lucerna]
"""
import argparse
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
GAME = os.path.dirname(HERE)
MARK = "screen.run([\n"
UPDATE = "  update = update,\n"
START = '{"seed": 7, "depth": 2, "items": ["mapping", "shortbow", "arrow", "mace"]}'


# The writing of the screen and how many values each call takes.
CALLS = {"screen.put(": ("probe.put(", 5), "screen.print(": ("probe.write(", 5), "screen.fill(": ("probe.fill(", 7)}


def values(text, start):
    """The end of the call whose values begin at start, and how many they are."""
    depth, count, i, strings = 0, 1, start, []
    while True:
        c = text[i]
        if strings and strings[-1] == "text":
            if c == "\\":
                i += 1
            elif c == '"':
                strings.pop()
            elif text.startswith("%(", i):
                strings.append(depth)
                depth += 1
                i += 1
        elif c == '"':
            strings.append("text")
        elif c in "([{":
            depth += 1
        elif c in ")]}":
            if depth == 0:
                return i, count
            depth -= 1
            if strings and strings[-1] == depth:
                strings.pop()
        elif c == "," and depth == 0:
            count += 1
        i += 1


def probed(text):
    """The script with its writing sent through probe.nox, every value given."""
    for call, (probe, most) in CALLS.items():
        out, at = [], 0
        while True:
            found = text.find(call, at)
            if found < 0:
                break
            end, count = values(text, found + len(call))
            out.append(text[at:found] + probe + text[found + len(call):end] + ", nil" * (most - count))
            at = end
        text = "".join(out) + text[at:]
    return "import probe;\n" + text


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--engine", default=os.path.join(GAME, "..", "..", "build", "lucerna"))
    parser.add_argument("--log", action="store_true", help="print every line of the run")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as work:
        copy = os.path.join(work, "avernus")
        shutil.copytree(GAME, copy, ignore=shutil.ignore_patterns("tools", "__pycache__"))
        path = os.path.join(copy, "main.nox")
        with open(path) as file:
            main_nox = file.read()
        with open(os.path.join(HERE, "sizes.nox")) as file:
            check = file.read()
        if main_nox.count(MARK) != 1 or main_nox.count(UPDATE) != 1:
            sys.exit("sizes.py: main.nox has changed where the check goes in")
        main_nox = main_nox.replace(MARK, check + "\n" + MARK)
        main_nox = main_nox.replace(UPDATE, "  update = fun(seconds) { sized(); if not game.restoring { update(seconds); } },\n")
        with open(path, "w") as file:
            file.write(probed(main_nox))
        for name in ("ui.nox", "view.nox"):
            with open(os.path.join(copy, name)) as file:
                text = file.read()
            with open(os.path.join(copy, name), "w") as file:
                file.write(probed(text))
        shutil.copy(os.path.join(HERE, "probe.nox"), copy)
        store = os.path.join(work, "store")
        os.mkdir(store)
        with open(os.path.join(store, "avernus.start"), "w") as file:
            file.write(START)
        env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_RENDER_DRIVER="software", SDL_AUDIO_DRIVER="dummy")
        run = subprocess.run([args.engine, path, "--store", store, "--frames", "5000"], env=env, capture_output=True, text=True, timeout=600)
    lines = (run.stdout + run.stderr).splitlines()
    good = [line for line in lines if line.startswith("ok ")]
    bad = [line for line in lines if line.startswith("FAIL ")]
    done = any(line.startswith("SIZES DONE") for line in lines)
    for line in lines if args.log else bad:
        print(line)
    if not done:
        print("\n".join(lines[-15:]))
        sys.exit("sizes.py: the run did not end")
    print("%d pictures right, %d faults" % (len(good), len(bad)))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
