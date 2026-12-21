# The terminal module

What a game in words (`lucerna GAME --text`, see
[tools](tools.md#a-game-in-words)) says and is told with. Where a person
reads and types at a terminal, a line may be set apart by a style and a
line asked for shows a prompt; anywhere else (a pipe, a file, a test,
another program) the same lines are plain text, so what reads them needs
to know of neither.

| Function | What it does |
| --- | --- |
| `terminal.say(text)`, `terminal.say(text, style)` | Prints the line. The style is `"bold"`, `"dim"`, `"red"`, `"green"`, `"yellow"` or `"cyan"`; any other, or `nil`, is plain. |
| `terminal.hear()`, `terminal.hear(prompt)` | The next line typed, without its line break, or `nil` when there are no more. The prompt is written before it where a person types. |

The colours are the terminal's own, by the names it gives them: the
reader chose them, and what is hard to read in one scheme is theirs to
change. Styles are left out when the `NO_COLOR` environment variable is
set ([no-color.org](https://no-color.org)); the prompt is not, for it is
no colour. A style only sets a line apart: say nothing by it alone, since
a reader of the screen does not speak it.
