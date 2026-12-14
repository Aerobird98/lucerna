#!/usr/bin/env python3
"""Checks that a saved game can find every class.

    python3 games/avernus/tools/classes.py

A snapshot of a game names the class of each object in it, and
`classes()` in main.nox finds a class by that name among what the
modules it lists give out. So a class defined in one of those modules
and not in the map the module returns would break loading, and only
when a game holding such an object is loaded. This reads the sources
and fails if there is one, or if two classes share a name.
"""
import os, re, sys

GAME = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    source = open(os.path.join(GAME, "main.nox"), encoding="utf-8").read()
    found = re.search(r"fun classes\(\) \{.*?for module in \[(.*?)\]", source, re.S)
    assert found, "main.nox: the list of modules in classes() not found"
    modules = [name.strip() for name in found.group(1).split(",")]
    problems, seen = [], {}
    for name in modules:
        path = os.path.join(GAME, name + ".nox")
        if not os.path.exists(path):
            continue  # A module of the engine.
        text = open(path, encoding="utf-8").read()
        given = text[text.rindex("\nreturn ["):]
        for one in re.findall(r"^class (\w+)", text, re.M):
            if not re.search(r"= %s\b" % one, given):
                problems.append("%s.nox: class %s is not in what the module returns" % (name, one))
            if one in seen:
                problems.append("class %s is in %s.nox and %s.nox" % (one, seen[one], name))
            seen[one] = name
    # A class anywhere else would not be found at all.
    for file in sorted(os.listdir(GAME)):
        if file.endswith(".nox") and file[:-4] not in modules + ["main", "play"]:
            for one in re.findall(r"^class (\w+)", open(os.path.join(GAME, file), encoding="utf-8").read(), re.M):
                problems.append("%s: class %s is in a module classes() does not list" % (file, one))
    for line in problems:
        print(line)
    print("%d classes in %d modules, %d problems" % (len(seen), len(modules), len(problems)))
    sys.exit(1 if problems else 0)


if __name__ == "__main__":
    main()
