// What an editor runs the program for (modes.hpp): its debugger, and the
// tests of files.
#ifdef LUCERNA_DAP
    #include <cstdlib>
    #include <filesystem>
    #include <memory>
    #include <string>

    #include "../core/disk.hpp"
    #include "../core/grid.hpp"
    #include "../script/script.hpp"
    #include "modes.hpp"
    #include "options.hpp"
    #include "source.hpp"

extern "C" {
    #include "dap.h"
    #include "test.h"
}

namespace lucerna {

// The editor's debugger (Nox's debug adapter, cli/dap.c): the game it
// launches is played as ever, its scripts in the debugger, what they print
// in the editor's console. Standard output is the editor's.
int runForEditor(const char *program, char **, int, const NoxDebugIO *io, DapPrintFn print, void *printData,
                 void *) {
    Options options;
    options.main = program;
    options.named = true;
    options.debugIO = io;
    options.print = [print, printData](const char *text) { print(text, printData); };
    return options.text ? text(options) : play(options);
}

// The tests of an editor or a terminal (Nox's test runner, cli/test.c):
// each file's VM is made as a game's is, so the engine's modules are there.
struct Tested {
    Grid grid;
    Script script{grid};
    // A store of the file's own: empty when its tests begin, gone after.
    TempFolder store{"lucerna-test"};
};

NoxVM *openForTest(const char *file, NoxWriteFn write, NoxErrorFn error, void *data) {
    auto &tested = *static_cast<std::unique_ptr<Tested> *>(data);
    tested = std::make_unique<Tested>();
    if (const char *all = std::getenv("LUCERNA_COVERAGE")) tested->script.setCoverage(all, true);
    // A test that draws has the grid looked at as it is drawn on.
    tested->script.setStrict(true);
    // A test goes the same way every time: what it leaves to chance
    // (a generator given no seed) falls as it fell before.
    tested->script.setEntropySeed(0);
    tested->script.setStoreDir(tested->store.path());
    const std::filesystem::path own = pathOf(file).parent_path();
    tested->script.setReader(scriptReader(folderReader(own.filename() == "tests" ? own.parent_path() : own)));
    NoxVM *vm = tested->script.prepare(pathOf(file));
    tested->script.setErrorHook([vm, error](int type, const char *chunk, int line, const char *message) {
        error(vm, static_cast<NoxErrorType>(type), chunk, line, message);
    });
    if (write != nullptr) tested->script.setPrinter([vm, write](const char *text) { write(vm, text); });
    return vm;
}

void closeForTest(NoxVM *, void *data) { static_cast<std::unique_ptr<Tested> *>(data)->reset(); }

std::unique_ptr<Tested> tested;
const TestRunner testRunner{openForTest, closeForTest, &tested};

int debugForEditor() {
    // Tests are debugged in VMs made as for --test; the game runs what
    // is typed in the editor's console between its frames, and goes
    // back a step there for Step Back.
    DapRunner runner{runForEditor, nullptr, &testRunner, true, backForEditor};
    return runDebugAdapter(&runner);
}

int test(char **files, int count) { return runTests(&testRunner, nullptr, files, count); }

}  // namespace lucerna
#endif
