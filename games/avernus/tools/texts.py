#!/usr/bin/env python3
"""Checks the texts of Avernus (english.nox, and the other languages) against the code that uses them.

    python3 games/avernus/tools/texts.py

It fails (exit code 1) when the code asks for a text that is not there,
when a text has a {name} the code gives no value for, when a text is used
nowhere, when another language lacks a text of English or has one more, or a
{name} more in one, or a letter the font cannot show, when a text asks for a
form its language's grammar has no rule for ({acc name}), or when it breaks
a rule of texts.md that a machine can check (a space at either end, British
spelling, the name of a key in a sentence, a message with no full stop). It
prints how many texts and words each group holds.
"""
import glob
import os
import re
import sys

GAME = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(*path):
    with open(os.path.join(GAME, *path), encoding="utf-8") as file:
        return file.read()


def string(source, i):
    """The Nox string that opens at source[i]: (index after it, its parts).
    A part is text or ('x', expression) for an interpolation %(...)."""
    parts, text, i = [], "", i + 1
    while True:
        c = source[i]
        if c == "\\":
            text += source[i:i + 2]
            i += 2
        elif c == '"':
            if text:
                parts.append(text)
            return i + 1, parts
        elif c == "%" and source[i + 1] == "(":
            if text:
                parts.append(text)
            text, depth, k, inner = "", 1, i + 2, ""
            while True:
                ch = source[k]
                if ch == '"':
                    end, _ = string(source, k)
                    inner += source[k:end]
                    k = end
                    continue
                if ch == "(":
                    depth += 1
                if ch == ")":
                    depth -= 1
                    if depth == 0:
                        break
                inner += ch
                k += 1
            parts.append(("x", inner))
            i = k + 1
        else:
            text += c
            i += 1


def plain(text):
    """The values a text names, a {Name} with a capital as its `name` (texts.fill)."""
    return {name[:1].lower() + name[1:] for name in re.findall(r"\{(?:\w+ )*(\w+)\}", text)}


def allowed(english, path):
    """The values a text of another language may name: those the English
    text names, and those of the other shapes of the same line (what is
    said of you and of another is given the same values)."""
    group = path.rsplit(".", 1)[0] + "."
    names = set()
    for other, text in english.items():
        if isinstance(text, str) and (other == path or (other.startswith(group) and "." not in other[len(group):])):
            names |= plain(text)
    return names


def tables(source):
    """The table of texts of a language's module: {table name: {path: text or list}}."""
    found = {}
    for match in re.finditer(r"^def (\w+) = \[", source, re.M):
        name = match.group(1)
        if not re.fullmatch(r"[A-Z]{2}", name):
            continue
        paths, stack, i = {}, [], match.end()
        while True:
            c = source[i]
            if source.startswith("//", i):
                i = source.index("\n", i)
            elif c == '"':
                i, parts = string(source, i)
                paths.setdefault(".".join(stack), []).append("".join(p for p in parts if isinstance(p, str)))
            elif c == "]":
                if not stack:
                    break
                stack.pop()
                i += 1
            else:
                entry = re.match(r'(\w+) = (\[|")', source[i:])
                if entry and entry.group(2) == "[":
                    stack.append(entry.group(1))
                    i += entry.end()
                elif entry:
                    i, parts = string(source, i + entry.end() - 1)
                    paths[".".join(stack + [entry.group(1)])] = "".join(p for p in parts if isinstance(p, str))
                else:
                    i += 1
        found[name] = paths
    return found


def argument(source, i):
    """The end of the argument that begins at source[i], and its strings."""
    depth, strings = 0, []
    while True:
        c = source[i]
        if c == '"':
            end, parts = string(source, i)
            if depth == 0 or source[i - 2:i] in ("{ ", "( "):
                strings.append(parts)
            i = end
            continue
        if c in "([{":
            depth += 1
        elif c in ")]}":
            if depth == 0:
                return i, strings
            depth -= 1
        elif c == "," and depth == 0:
            return i, strings
        i += 1


def names(source, i):
    """The names of the values in the map that begins at source[i] == '[': those
    before a =, and in one that begins with = (`[= item, verb = "bites"]`) those
    that stand alone."""
    alone = source.startswith("[= ", i)
    i += 3 if alone else 1
    depth, found, start = 0, [], i
    while True:
        c = source[i]
        if c == '"':
            i, _ = string(source, i)
            continue
        if depth == 0 and c in ",]":
            name = re.match(r"(\w+) = " if not alone else r"(\w+)(?: = |$)", source[start:i].strip())
            if name:
                found.append(name.group(1))
            start = i + 1
            if c == "]":
                return found
        depth += (c in "([{") - (c in ")]}")
        i += 1


# The texts in which a colon leads in words to say or to press, not a value
# filled in.
LISTS = {"command.pack.about", "message.game.trial", "prose.whatTakes", "screen.restoring", "screen.unwatched", "title.noSeed", "help.keys"}


def main():
    source = read("core", "texts.nox")
    # A language is a module of its own, named in LANGUAGES (`hu =
    # hungarian`): its table is the one of two capital letters there, and
    # the forms its texts may ask for are the rules of its grammar.
    languages, forms = {}, {}
    named = re.search(r"^def LANGUAGES = \[(.*)\];", source, re.M).group(1)
    for module in re.findall(r"\w+ = (\w+)", named):
        source = read("languages", module + ".nox")
        rules = re.search(r"^def GRAMMAR = \[\n(.*?)^\];", source, re.M | re.S).group(1)
        for name, paths in tables(source).items():
            languages[name], forms[name] = paths, set(re.findall(r"^  (\w+) = ", rules, re.M))
    english = languages["EN"]
    # The letters a language may be written with beside the plain ones:
    # those of LETTERS (looks.nox), and those the font has in their own cells.
    looks = read("outputs", "looks.nox")
    letters = set(re.findall(r'\["(.)", ".+?"\]', looks[looks.index("def LETTERS"):looks.index("def SCROLLS")])) | set("áéíóúöüÖÜ")
    problems, used = [], set()
    for file in sorted(glob.glob(os.path.join(GAME, "*.nox")) + glob.glob(os.path.join(GAME, "*", "*.nox"))):
        source = read(file)
        where = os.path.basename(file)
        # A text is asked for by its path: of texts.nox itself, or of the
        # game, which says a line by its path and its values (Game.say and
        # the like; a blow's after who strikes and who is struck).
        for match in re.finditer(r"texts\.(get|fill|has|either|line)\(|->(say|mention|cheer|note)\(", source):
            # (Not the log's own note, nor a line said to the game in words.)
            if match.group(2) and re.search(r"\b(log|table|spoken)$", source[:match.start()]):
                continue
            line = source.count("\n", 0, match.start()) + 1
            start = match.end()
            end, strings = argument(source, start)
            for parts in strings:
                if any(not isinstance(p, str) for p in parts):
                    # A whole group named by a value ("%(felt).you") may be any
                    # group: it must fit one, and the group is used where the
                    # value is written (see below).
                    whole = not isinstance(parts[0], str)
                    shape = "".join(re.escape(p) if isinstance(p, str) else (r"[\w.]+" if whole and i == 0 else r"\w+") for i, p in enumerate(parts))
                    hits = [path for path in english if re.fullmatch(shape, path)]
                    if not whole:
                        used.update(hits)
                    if not hits:
                        problems.append(f"{where}:{line}: no text fits {shape}")
                    continue
                path = parts[0] if parts else ""
                if path not in english:
                    if match.group(1) not in ("has", "either"):
                        problems.append(f"{where}:{line}: no text at {path}")
                    continue
                used.add(path)
                if isinstance(english[path], list):
                    continue
                wanted = set(re.findall(r"\{(?:\w+ )*(\w+)\}", english[path]))
                given = set(names(source, source.index("[", end))) if source[end] == "," and match.group(1) not in ("get", "has", "either") else set()
                # (A {Name} with a capital is the value `name`: texts.fill.)
                given |= {name[:1].upper() + name[1:] for name in given}
                if wanted - given:
                    problems.append(f"{where}:{line}: {path} is given no {', '.join(sorted(wanted - given))}")
        # A line told by Game.told or cheered: its group must have both
        # texts, and the values must fill them; the one about another gets
        # the actor's names and `verbs` from Game.forms.
        # The key may be chosen (`if`) or name a group by a value
        # ("message.barrel.%(what)"): every group that fits is checked.
        for match in re.finditer(r"->(?:told|toldThen|cheered|forms)\(", source):
            line = source.count("\n", 0, match.start()) + 1
            end, _ = argument(source, match.end())
            end, keys = argument(source, end + 2)
            given = set(names(source, source.index("[", end)))
            given |= {name[:1].upper() + name[1:] for name in given}
            for parts in keys:
                shape = "".join(re.escape(p) if isinstance(p, str) else r"\w+" for p in parts)
                # (A `heard` is said of one out of sight, where there is one.)
                used.update(path for path in english if re.fullmatch(shape + r"\.heard", path))
                for form, more in ((".you", set()), (".it", {"Actor", "actor"} | ({"verbs"} if "verb" in given else set()))):
                    hits = [path for path in english if re.fullmatch(shape + re.escape(form), path)]
                    if not hits:
                        problems.append(f"{where}:{line}: no text fits {shape + form}")
                    for path in hits:
                        used.add(path)
                        wanted = set(re.findall(r"\{(?:\w+ )*(\w+)\}", english[path]))
                        if wanted - given - more:
                            problems.append(f"{where}:{line}: {path} is given no {', '.join(sorted(wanted - given - more))}")
        # A blow told by Game.tell (after who strikes and who is struck):
        # its group must have the three texts, and the values fill each.
        for match in re.finditer(r"->tell\(", source):
            if source[:match.start()].endswith(("known", "world", "w")):
                continue
            line = source.count("\n", 0, match.start()) + 1
            end, _ = argument(source, match.end())
            end, _ = argument(source, end + 2)
            end, keys = argument(source, end + 2)
            given = set(names(source, source.index("[", end)))
            given |= {name[:1].upper() + name[1:] for name in given}
            for parts in keys:
                path = "".join(p for p in parts if isinstance(p, str))
                for form in (".you", ".yours", ".it"):
                    if path + form not in english:
                        problems.append(f"{where}:{line}: no text at {path + form}")
                        continue
                    used.add(path + form)
                    wanted = set(re.findall(r"\{(?:\w+ )*(\w+)\}", english[path + form]))
                    if wanted - given:
                        problems.append(f"{where}:{line}: {path + form} is given no {', '.join(sorted(wanted - given))}")
        for match in re.finditer(r'texts\.dress\(\w+, "(\w+)"\)', source):
            used.update(path for path in english if path.startswith(match.group(1) + "."))
        # A text named in full as data (what a tile `refuses` with), or a
        # group of them (a `felt` of Game.befall: "message.herb.heal" for
        # its .you and .it), is used, and must be there.
        for match in re.finditer(r'"([a-z]\w*(?:\.\w+)+)"', source):
            used.update({match.group(1)} & set(english))
            if match.group(1).startswith("message.") and not any(path == match.group(1) or path.startswith(match.group(1) + ".") for path in english):
                line = source.count("\n", 0, match.start()) + 1
                problems.append(f"{where}:{line}: no text at {match.group(1)}")
            used.update(path for path in english if path.startswith(match.group(1) + ".") and path.count(".") == match.group(1).count(".") + 1)
    for path in english:
        if path not in used:
            problems.append(f"texts: {path} is used nowhere")
    for name, paths in languages.items():
        for path, text in paths.items():
            asked = {form for one in (text if isinstance(text, list) else [text]) for some in re.findall(r"\{((?:\w+ )+)\w+\}", one) for form in some.split()}
            if asked - forms[name]:
                problems.append(f"texts: {name} {path} asks for {', '.join(sorted(asked - forms[name]))}, a form its grammar has no rule for")
        if name == "EN":
            continue
        for path, text in paths.items():
            if path not in english:
                problems.append(f"texts: {name} has {path}, which English lacks")
            elif isinstance(text, str) and plain(text) - allowed(english, path):
                problems.append(f"texts: {name} {path} has a name the English text lacks")
        for path, text in paths.items():
            odd = {c for one in (text if isinstance(text, list) else [text]) for c in one if ord(c) > 126 and c not in letters}
            if odd:
                problems.append(f"texts: {name} {path} has {' '.join(sorted(odd))}, which the font cannot show")
        problems.extend(f"texts: {name} lacks {path}" for path in english if path not in paths)

    # The rules of games/avernus/texts.md that a machine can hold a text to.
    british = re.compile(r"\b(armour|colour|paralys(ed|ing)|clamour|burnt|grey|centre|defence)", re.I)
    for path, text in english.items():
        for one in text if isinstance(text, list) else [text]:
            if one != one.strip():
                problems.append(f"texts: {path} begins or ends with a space")
            if british.search(re.sub(r"\{[\w ]+\}", "", one)):
                problems.append(f"texts: {path} is not in American spelling")
            if re.search(r"\(?\b[a-z0-9]: ", one) or re.search(r"\b(f[0-9]+|esc|enter|tab)\b", one) and not path.startswith("help."):
                problems.append(f"texts: {path} names a key")
            if path.startswith("message.") and re.search(r"^[A-Z{].*[a-z}\])]$", one) and " " in one and not path.startswith("message.archive"):
                problems.append(f"texts: {path} is a sentence with no full stop")

    # A colon stands only between a label and its value (texts.md, Marks).
    value = re.compile(r"\{[^}]+\}([.!,)/]| [({/]|-| of |\. |$)")
    for name, paths in languages.items():
        for path, text in paths.items():
            for one in text if isinstance(text, list) else [text]:
                for match in re.finditer(r": ", one):
                    if not value.match(one, match.end()) and one[match.start() - 1] != "}" and path not in LISTS:
                        problems.append(f"texts: {name} {path} has a colon that leads in no value")

    groups = {}
    for path, text in english.items():
        group = groups.setdefault(path.split(".")[0], [0, 0])
        for one in text if isinstance(text, list) else [text]:
            group[0] += 1
            group[1] += len(re.sub(r"\{[\w ]+\}", "", one).split())
    for group, (count, words) in sorted(groups.items(), key=lambda item: -item[1][1]):
        print(f"{group:10} {count:4} texts {words:5} words")
    print(f"{'all':10} {sum(g[0] for g in groups.values()):4} texts {sum(g[1] for g in groups.values()):5} words")
    for problem in problems:
        print(problem)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
