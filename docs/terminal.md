# The terminal module

What a game in words (`lucerna GAME --text`, see [tools](tools.md#a-game-in-words)) says and is told with.
Where a person reads and types at a terminal, a line may be set apart by a style.
A line asked for shows a prompt there.
Anywhere else (a pipe, a file, a test, another program) the same lines are plain text.
So what reads them needs to know of neither.

| Function | What it does |
| --- | --- |
| `terminal.say(text)`, `terminal.say(text, style)` | Prints the line. The style is `"bold"`, `"dim"`, `"red"`, `"green"`, `"yellow"` or `"cyan"`; any other, or `nil`, is plain. |
| `terminal.hear()`, `terminal.hear(prompt)`, `terminal.hear(prompt, words)` | The next line typed, without its line break, or `nil` when there are no more. |

The prompt of `terminal.hear` is written before the line where a person types.
`words` is a list of the words a line is made of, for the editor below to complete.

Where a person types at a terminal the line is typed in the line editor of Nox, the one its REPL has.

| Key | What it does |
| --- | --- |
| The arrows, Home, End | Move in the line. |
| Ctrl+W, Ctrl+U | Take a word or the line away. |
| Up and down arrows | Bring earlier lines back. |
| Tab | Completes the word half typed among `words`, and lists them where more than one fits. |
| Ctrl+L | Clears the screen. |

Ctrl+D on an empty line and Ctrl+C end the input: `hear` gives `nil`.
A line that is piped in, or typed at a terminal the editor cannot drive, is read as it comes.

A screen reader speaks what a program writes, so the editor writes only what a key changes.
That is a typed letter alone, and at a letter taken back nothing but the cell wiped (`tools/typed.py` checks it byte by byte).
Should a reader and the editor still not get on, `--plain` beside `--text` leaves the lines to the terminal, as before there was an editor.
Then there are no arrows, no history and no Tab, only what the terminal itself gives.

The colours are the terminal's own, by the names it gives them.
The reader chose them, and what is hard to read in one scheme is theirs to change.
Styles are left out when the `NO_COLOR` environment variable is set ([no-color.org](https://no-color.org)); the prompt is not, for it is no colour.
A style only sets a line apart: say nothing by it alone, since a reader of the screen does not speak it.
