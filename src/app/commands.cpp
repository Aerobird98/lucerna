// The modes of the program that open no window: pack, fuse, check and
// the game in words (modes.hpp).
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

#include "../pack/pack.hpp"
#include "../script/script.hpp"
#include "files.hpp"
#include "modes.hpp"
#include "options.hpp"
#include "proofs.hpp"
#include "source.hpp"

#ifdef LUCERNA_DAP
extern "C" {
    #include "line.h"
}
#endif

namespace lucerna {

#ifdef LUCERNA_DAP
namespace {

// Completes the word typed among the words given: the line editor asks
// with the text and where the cursor is.
void completeWord(const char *text, size_t position, size_t *wordStart, LineCompletions *completions, void *data) {
    const auto *words = static_cast<const std::vector<std::string> *>(data);
    size_t start = position;
    while (start > 0 && text[start - 1] != ' ') start--;
    *wordStart = start;
    std::string typed(text + start, position - start);
    for (const std::string &word : *words) {
        if (word.size() >= typed.size() && word.compare(0, typed.size(), typed) == 0) lineAddCompletion(completions, word.c_str());
    }
}

// A line typed at the terminal with Nox's own line editor, the one of its
// REPL: the line is edited, earlier lines come back and Tab completes a
// word. False at the end of the input, and when the line is left with
// Ctrl+C, which ends a program here as it does anywhere.
Script::LineEditor lineEditor(bool styled) {
    return [styled](const std::string &prompt, const std::vector<std::string> &words, std::string &line) {
        LineConfig config = {};
        config.prompt = prompt.c_str();
        config.continuation = "";
        config.colors = styled;
        config.complete = words.empty() ? nullptr : completeWord;
        config.data = const_cast<std::vector<std::string> *>(&words);
        char *typed = lineRead(&config);
        if (typed == nullptr) return false;
        line = typed;
        std::free(typed);
        if (lineAbandoned()) return false;
        if (line.find_first_not_of(' ') != std::string::npos) lineHistoryAdd(line.c_str());
        return true;
    };
}

}  // namespace
#endif

// lucerna pack FOLDER [FILE]: the game of a folder as one file.
int pack(int argc, char **argv) {
    if (argc < 3 || argc > 4) {
        std::cerr << kUsage;
        return 2;
    }
    std::filesystem::path folder = argv[2];
    std::filesystem::path out;
    if (argc == 4) {
        out = argv[3];
    } else {
        out = std::filesystem::absolute(folder / "").parent_path().filename();
        out += kPackageExtension;
    }
    std::string bytes;
    std::string error;
    if (!packFolder(folder, LUCERNA_VERSION, bytes, error)) {
        std::cerr << "lucerna pack: " << error << "\n";
        return 1;
    }
    if (!writeWhole(out, bytes)) {
        std::cerr << "lucerna pack: cannot write " << out.string() << "\n";
        return 1;
    }
    std::cout << out.string() << ": " << bytes.size() << " bytes\n";
    return 0;
}

// lucerna fuse FILE PROGRAM: a copy of this program that is the game.
int fuse(int argc, char **argv) {
    if (argc != 4) {
        std::cerr << kUsage;
        return 2;
    }
    std::string package;
    std::string error;
    if (!readWhole(argv[2], package) || !Package::open(package, error)) {
        std::cerr << "lucerna fuse: " << argv[2] << ": " << (error.empty() ? "cannot read it" : error) << "\n";
        return 1;
    }
    std::string program;
    std::filesystem::path own = ownProgram();
    if (own.empty() || !readWhole(own, program)) {
        std::cerr << "lucerna fuse: cannot read the program itself\n";
        return 1;
    }
    std::filesystem::path out = argv[3];
    if (!writeWhole(out, fused(program, package))) {
        std::cerr << "lucerna fuse: cannot write " << out.string() << "\n";
        return 1;
    }
    // As the program itself may be run, so may its copy.
    std::error_code failed;
    std::filesystem::permissions(out, std::filesystem::status(own, failed).permissions(), failed);
    std::cout << out.string() << "\n";
    return 0;
}

// lucerna check GAME: the mistakes of a game's scripts that can be found
// without running them, with the engine's modules there as when it runs.
int check(int argc, char **argv) {
    if (argc != 3) {
        std::cerr << kUsage;
        return 2;
    }
    Options options;
    options.main = argv[2];
    Source source;
    std::string error;
    if (!findSource(options, true, source, error)) {
        std::cerr << "lucerna check: " << error << "\n";
        return 1;
    }
    Grid grid;
    Script script(grid);
    script.setReader(scriptReader(source.read));
    // A game in a folder has its tests beside its main script, or in its
    // folder `tests`.
    std::vector<std::filesystem::path> tests;
    std::vector<std::filesystem::path> tools;
    std::error_code failed;
    if (!source.folder.empty()) {
        for (const std::filesystem::path &folder : {source.folder, source.folder / "tests"}) {
            for (std::filesystem::directory_iterator it(folder, failed), end; !failed && it != end; it.increment(failed)) {
                std::string leaf = it->path().filename().string();
                if (leaf.size() > 9 && leaf.compare(leaf.size() - 9, 9, "_test.nox") == 0) tests.push_back(it->path());
            }
        }
        std::sort(tests.begin(), tests.end());
        // And what it runs as a text view (--text), if it has one.
        if (std::filesystem::exists(source.folder / "text.nox", failed)) tests.push_back(source.folder / "text.nox");
        for (std::filesystem::directory_iterator it(source.folder / "tools", failed), end; !failed && it != end; it.increment(failed)) {
            if (it->path().extension() == ".nox") tools.push_back(it->path());
        }
        std::sort(tools.begin(), tools.end());
    }
    // What it finds is written as it is found.
    return script.check(source.main, tests, tools) ? 0 : 1;
}

// lucerna [game] --text: the game in words. No window is opened: the
// game's text.nox runs in place of its main.nox, reads the lines typed
// (`read`) and prints what it has to say, until the script ends. What a
// line means is the game's own.
int text(const Options &options) {
    Source source;
    std::string error;
    if (!findSource(options, options.named, source, error)) {
        std::cerr << "lucerna: " << error << "\n";
        return 1;
    }
    if (source.launcher) {
        std::cerr << "lucerna: --text plays a game: name one\n";
        return 2;
    }
    // A proof to play again: its store, as the run began, in a folder of
    // its own.
    std::optional<Proof> proof;
    std::filesystem::path replayStore;
    if (!options.replay.empty()) {
        proof = proofToReplay(options, replayStore);
        if (!proof) return 1;
    }
    consoleInUtf8();
    Grid grid;
    Script script(grid);
    configure(script, options);
    script.setReader(scriptReader(source.read));
    // A line is seen as soon as it is said, also by a program that reads them.
    script.setPrinter([](const char *said) {
        std::fputs(said, stdout);
        std::fflush(stdout);
    });
    bool styled = consoleStyled();
    script.setTerminal(consoleTyped(), styled);
#ifdef LUCERNA_DAP
    // Where the editor cannot drive the terminal, or is not wanted, lines
    // are read as they come.
    if (!options.plain && consoleTyped() && lineInteractive()) script.setLineEditor(lineEditor(styled));
#endif
    std::filesystem::path store = proof ? replayStore : options.store.empty() ? userFolder(source.name) : options.store;
    if (!store.empty()) script.setStoreDir(store);
    // The black box of this run, as the window keeps one (play.cpp): what
    // the run began from and every line typed. The box a run that ended
    // without quitting left is kept as a proof, and a crash is told.
    Recorder box;
    if (proof) {
        script.setEntropySeed(proof->entropy);
        // The lines of its tape are heard first; --proof ends with them,
        // --replay goes on with what is typed.
        std::size_t taped = 0;
        script.setLineSource([&proof, &options, taped](std::string &line, bool &more) mutable {
            for (; taped < proof->tape.size(); taped++) {
                if (std::optional<std::string> text = tape::heard(proof->tape[taped])) {
                    line = *text;
                    more = true;
                    taped++;
                    return true;
                }
                if (proof->tape[taped] == tape::end()) break;
            }
            more = false;
            return options.proofOnly || taped < proof->tape.size();
        });
    } else if (!store.empty()) {
        std::string crash;
        std::filesystem::path crashed = boxLeft(store, source.name, crash);
        if (!crashed.empty()) {
            std::cerr << "lucerna: the last time the game ran, it ended so:\n" << crash << "\nlucerna: proof kept in "
                      << crashed.string() << "\n";
        }
        if (box.begin(store / kBox, LUCERNA_VERSION, source.name, script.entropySeed(), store)) box.catchCrashes();
        script.setLineTap([&box](const std::string *line) {
            box.give(line != nullptr ? tape::line(*line) : tape::end());
            box.flush();
        });
    }
    std::filesystem::path main = source.main;
    main.replace_filename("text.nox");
    bool played = script.load(main);
    if (!played) {
        // (The script's error is told as it happens.)
        if (box.recording()) {
            std::filesystem::path proved = keepProof(box, store, source.name, script.error(), script.report());
            if (!proved.empty()) std::cerr << "lucerna: proof kept in " << proved.string() << "\n";
        }
    }
    box.end();
    if (!replayStore.empty()) {
        std::error_code failed;
        std::filesystem::remove_all(replayStore, failed);
    }
    return played ? 0 : 1;
}

}  // namespace lucerna
