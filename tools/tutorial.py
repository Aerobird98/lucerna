#!/usr/bin/env python3
"""Checks that docs/tutorial.md shows the steps of tests/tutorial as they
are, so that the tutorial cannot drift from what Lucerna does. ctest
plays the steps themselves (lucerna_test, with their .keys and .grid);
this check is ctest's `tutorial`.

- A ```nox block whose first line is `// tests/tutorial/NAME.nox` shows
  the whole file; one whose first line ends in `, in part` shows lines
  that follow each other in the file.
- Every NAME.grid of the folder is shown as a plain ``` block.
- Every step is shown, at least in part.

Usage: tools/tutorial.py [ROOT]
"""
import pathlib, re, sys

root = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else ".")
document = root / "docs/tutorial.md"
folder = root / "tests/tutorial"

text = document.read_text(encoding="utf-8").replace("\r", "")
blocks = [(m.group(1), m.group(2)) for m in re.finditer(r"^```(\w*)\n(.*?)^```$", text, re.M | re.S)]

problems = []
shown = set()
for language, body in blocks:
    head, _, code = body.partition("\n")
    match = re.fullmatch(r"// (tests/tutorial/(\S+\.nox))(, in part)?", head) if language == "nox" else None
    if match is None:
        continue
    path = folder / match.group(2)
    shown.add(path.name)
    if not path.exists():
        problems.append(f"{match.group(1)}: shown, but there is no such file")
        continue
    source = path.read_text(encoding="utf-8").replace("\r", "").rstrip("\n") + "\n"
    if match.group(3):
        if code not in source:
            problems.append(f"{match.group(1)}: a part shown is not in the file as it is")
    elif code != source:
        problems.append(f"{match.group(1)}: shown otherwise than the file is")

pictures = {body.rstrip("\n") for language, body in blocks if language == ""}
for path in sorted(folder.glob("*.nox")):
    if path.name not in shown:
        problems.append(f"tests/tutorial/{path.name}: not shown in docs/tutorial.md")
    grid = path.with_suffix(".grid")
    if grid.exists() and grid.read_text(encoding="utf-8").replace("\r", "").rstrip("\n") not in pictures:
        problems.append(f"tests/tutorial/{grid.name}: not shown as it is in docs/tutorial.md")

for problem in problems:
    print(problem)
print(f"Tutorial: {len(shown)} steps " + ("shown as they are" if not problems else "differ"))
sys.exit(1 if problems else 0)
