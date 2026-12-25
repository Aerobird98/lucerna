#include <cstdio>
#include <iostream>

#include "args.hpp"
#include "nox.h"
#include "script.hpp"

namespace lucerna {

// The terminal module: lines said and heard, for a game played in words.
struct Script::Terminal {
    // The code a terminal takes for a style a line may be said in (a colour is
    // the terminal's own: it is the reader's choice of them), empty for any other.
    static std::string styleCode(std::string_view style) {
        static constexpr std::pair<std::string_view, const char *> codes[] = {
            {"bold", "1"},
            {"dim", "90"},
            {"red", "31"},
            {"green", "32"},
            {"yellow", "33"},
            {"cyan", "36"},
        };
        for (const auto &[name, code] : codes) {
            if (style == name) return code;
        }
        return "";
    }

    // terminal.say(text[, style]): prints a line, in that style where it is
    // shown to a person ("bold", "dim", "red", "green", "yellow", "cyan"; any
    // other, or none, is plain).
    static int say(NoxVM *vm, int) {
        std::string line(textArg(vm, 1));
        std::string code = given(vm, 2) ? styleCode(textArg(vm, 2)) : "";
        if (nox_has_error(vm)) return 0;
        Script &script = of(vm);
        if (script.styled_ && !code.empty()) line = "\x1b[" + code + "m" + line + "\x1b[0m";
        line += "\n";
        if (script.printer_) {
            script.printer_(line.c_str());
        } else {
            std::fputs(line.c_str(), stdout);
        }
        return 0;
    }

    // terminal.hear(prompt?, words?): the next line typed, without its line
    // break, or nil when there are no more. The prompt is shown before it where
    // a person types the lines, and a Tab may complete one of the words.
    static int hear(NoxVM *vm, int) {
        Script &script = of(vm);
        std::string prompt(given(vm, 1) ? textArg(vm, 1) : "");
        if (nox_has_error(vm)) return 0;
        std::vector<std::string> words;
        // (What is no list of words completes nothing.)
        if (nox_is_list(vm, 2)) {
            readList(vm, 2, [&](int, int at) {
                if (nox_is_string(vm, at)) words.emplace_back(textAt(vm, at));
                return true;
            });
        }
        // Every line heard is a new go for the script: it has its steps anew,
        // as a frame of the window has (setStepLimit).
        if (script.stepLimit_ > 0) nox_set_step_limit(vm, script.stepLimit_);
        std::string line;
        bool more = true;
        if (!script.source_ || !script.source_(line, more)) {
            if (script.typed_ && script.editor_) {
                // Where a person types, the host's editor takes the line, if it has one.
                more = script.editor_(prompt, words, line);
            } else {
                if (script.typed_ && !prompt.empty()) {
                    std::fputs(prompt.c_str(), stdout);
                    std::fflush(stdout);
                }
                more = static_cast<bool>(std::getline(std::cin, line));
                if (more && !line.empty() && line.back() == '\r') line.pop_back();
            }
            if (script.tap_) script.tap_(more ? &line : nullptr);
        }
        if (!more) return 0;
        nox_push_lstring(vm, line.data(), line.size());
        return 1;
    }
};

const NoxFunction Script::kTerminal[] = {
    {"say", Terminal::say, 1, 2},
    {"hear", Terminal::hear, 0, 2},
    {nullptr, nullptr, 0, 0},
};

}  // namespace lucerna
