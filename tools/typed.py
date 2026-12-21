"""Types at a game in words as a person would, and reads its screen.

    python3 tools/typed.py LUCERNA GAME NOX_TOOLS

Runs `LUCERNA GAME --text` on a pseudo-terminal (Nox's tools/terminal.py,
found in NOX_TOOLS) with the game of tests/typed, which says every line
back. The keys go in, and what the terminal would show is compared: the
prompt, a line edited in its middle, words completed with Tab, a line
brought back from the history, and the input left with Ctrl+C.

Then what is written for each key is compared byte by byte: a screen
reader speaks what is written, so a key must write what it changes and no
more. And with `--plain` the editor must stay out of it: the terminal
itself shows what is typed.
"""

import os
import stat
import sys
import tempfile


def main():
    lucerna, game, tools = sys.argv[1:4]
    sys.path.insert(0, tools)
    import terminal

    if os.name == "nt" or not terminal.terminal_available():
        print("no pseudo-terminal here: skipped")
        return 0
    folder = tempfile.mkdtemp()

    def program(name, more):
        # The terminal starts one program with no words after it.
        path = os.path.join(folder, name)
        with open(path, "w") as file:
            store = os.path.join(folder, "store")
            file.write('#!/bin/sh\nexec "%s" "%s" --text %s --store "%s"\n' % (lucerna, game, more, store))
        os.chmod(path, os.stat(path).st_mode | stat.S_IEXEC)
        return path

    env = dict(os.environ, SDL_VIDEODRIVER="dummy", TERM="xterm")
    env.pop("NO_COLOR", None)
    left, up, enter, tab, ctrl_c = "\x1b[D", "\x1b[A", "\r", "\t", "\x03"
    # A piece that arrives at once is pasted text to the editor, so the
    # keys that act are pieces of their own.
    typed = [
        "nrth", left, left, left, "o", enter,  # A letter put in the middle.
        "wal", tab, " sou", tab, enter,        # Two words completed.
        "w", tab, "i", tab, enter,             # As far as two words agree, then the one.
        up, up, enter,                         # The line before the last, again.
        "left half way", ctrl_c,
    ]
    session = terminal.Terminal(program("typed.sh", ""), env)
    session.settle(1.0, first=True)
    for piece in typed:
        session.write(piece)
        session.settle(0.3)
    status, screen, raw = session.finish()
    rows = [row[0] for row in screen.rows()]
    wanted = [
        "×> north", "heard: north",
        "×> walk south", "heard: walk south",
        "×> wait", "heard: wait",
        "×> walk south", "heard: walk south",
        "×> left half way^C",
        "the end",
    ]
    at = 0
    for row in rows:
        if at < len(wanted) and row == wanted[at]:
            at += 1
    if status != 0 or at < len(wanted):
        print("the screen is not as it should be (exit %d); missing from: %r" % (status, wanted[at:at + 1]))
        for row in rows:
            print("  | " + row)
        return 1

    def answers(session, keys):
        """What is written for each of [keys]; those that are not as wanted."""
        wrong = []
        for key, expected in keys:
            before = len(session.impl.output)
            session.write(key)
            session.settle(0.3)
            written = bytes(session.impl.output[before:])
            if written != expected:
                wrong.append("%r writes %r, not %r" % (key, written, expected))
        return wrong

    backspace, ctrl_e, ctrl_d = "\x7f", "\x05", "\x04"
    session = terminal.Terminal(program("spoken.sh", ""), env)
    session.settle(1.0, first=True)
    wrong = answers(session, [
        ("l", b"l"),
        ("o", b"o"),
        ("\u00e9", "\u00e9".encode()),
        (backspace, b"\x1b[1D\x1b[K"),
        (left, b"\x1b[1D"),
        ("x", b"\x1b[Kxo\x1b[1D"),
        (ctrl_e, b"\x1b[1C"),
        ("\x17", b"\x1b[3D\x1b[K"),
        ("w", b"w"),
        ("a", b"a"),
        ("l", b"l"),
        (tab, b"k"),
    ])
    session.write(ctrl_c)
    session.finish()

    # Left to the terminal, a key is shown by the terminal and by nothing else.
    session = terminal.Terminal(program("plain.sh", "--plain"), env)
    session.settle(1.0, first=True)
    wrong += answers(session, [
        ("l", b"l"),
        ("o", b"o"),
        (backspace, b"\x08 \x08"),
        ("o", b"o"),
        (enter, b"\r\n\x1b[32mheard: lo\x1b[0m\r\n\xc3\x97> "),
    ])
    session.write(ctrl_d)
    status, screen, raw = session.finish()
    if wrong or status != 0:
        print("what is written for a key is not as it should be (exit %d):" % status)
        for line in wrong:
            print("  " + line)
        return 1

    print("typed: %d lines as they should be, every key writes what it changes" % len(wanted))
    return 0


if __name__ == "__main__":
    sys.exit(main())
