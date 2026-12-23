#include "script.hpp"

#include <cstdio>
#include <iostream>

#include "nox.h"

namespace lucerna {

// The styles a line may be said in, each by the code a terminal takes for
// it (the colours the terminal has: it is the reader's choice of them).
static const char *styleCode(const std::string &style) {
    static const std::pair<const char *, const char *> codes[] = {
        {"bold", "1"}, {"dim", "90"}, {"red", "31"}, {"green", "32"}, {"yellow", "33"}, {"cyan", "36"},
    };
    for (const auto &[name, code] : codes) {
        if (style == name) return code;
    }
    return nullptr;
}

// terminal.say(text[, style]): prints a line, in that style where it is
// shown to a person ("bold", "dim", "red", "green", "yellow", "cyan"; any
// other, or none, is plain).
int Script::terminalSay(NoxVM *vm, int argc) {
    size_t length = 0;
    const char *text = nox_check_string(vm, 1, &length);
    if (nox_has_error(vm)) return 0;
    std::string line(text, length);
    const char *code = nullptr;
    if (argc >= 2 && !nox_is_nil(vm, 2)) {
        size_t named = 0;
        const char *style = nox_check_string(vm, 2, &named);
        if (nox_has_error(vm)) return 0;
        code = styleCode(std::string(style, named));
    }
    Script &script = of(vm);
    if (script.styled_ && code != nullptr) line = std::string("\x1b[") + code + "m" + line + "\x1b[0m";
    line += "\n";
    if (script.printer_) {
        script.printer_(line.c_str());
    } else {
        std::fputs(line.c_str(), stdout);
    }
    return 0;
}

// terminal.hear([prompt]): the next line typed, without its line break,
// or nil when there are no more. The prompt is shown before it where a
// person types the lines.
int Script::terminalHear(NoxVM *vm, int argc) {
    Script &script = of(vm);
    std::string prompt;
    if (argc >= 1 && !nox_is_nil(vm, 1)) {
        size_t length = 0;
        const char *given = nox_check_string(vm, 1, &length);
        if (nox_has_error(vm)) return 0;
        prompt.assign(given, length);
    }
    std::vector<std::string> words;
    if (argc >= 2 && !nox_is_nil(vm, 2)) {
        // What is no list of words completes nothing.
        int count = nox_is_list(vm, 2) ? nox_len(vm, 2) : 0;
        for (int i = 0; i < count; i++) {
            nox_push_number(vm, i);
            nox_get_index(vm, 2);
            size_t length = 0;
            const char *word = nox_is_string(vm, -1) ? nox_to_string(vm, -1, &length) : nullptr;
            if (word != nullptr) words.emplace_back(word, length);
            nox_pop(vm, 1);
        }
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

void Script::openTerminal() {
    static const NoxFunction functions[] = {
        {"say", terminalSay, 1, 2},
        {"hear", terminalHear, 0, 2},
        {nullptr, nullptr, 0, 0},
    };
    nox_new_library(vm_, "terminal", functions);
    nox_register_module(vm_, "terminal");
}

}  // namespace lucerna
