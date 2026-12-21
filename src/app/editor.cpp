// What an editor runs the program for (modes.hpp): its debugger, and the
// tests of files.
#ifdef LUCERNA_DAP
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <random>
#include <string>
#include <system_error>

#include "../core/grid.hpp"
#include "../script/script.hpp"
#include "modes.hpp"
#include "options.hpp"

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
    std::filesystem::path store;
    ~Tested() {
        std::error_code failed;
        if (!store.empty()) std::filesystem::remove_all(store, failed);
    }
};

// A folder of the system's temporary ones that is not there yet, made.
std::filesystem::path storeForTest() {
    std::error_code failed;
    std::filesystem::path base = std::filesystem::temp_directory_path(failed);
    if (failed) return {};
    std::random_device random;
    for (int i = 0; i < 16; ++i) {
        std::filesystem::path dir = base / ("lucerna-test-" + std::to_string(random()));
        if (std::filesystem::create_directory(dir, failed) && !failed) return dir;
    }
    return {};
}

NoxVM *openForTest(const char *file, NoxWriteFn write, NoxErrorFn error, void *data) {
    auto &tested = *static_cast<std::unique_ptr<Tested> *>(data);
    tested = std::make_unique<Tested>();
    if (const char *all = std::getenv("LUCERNA_COVERAGE")) tested->script.setCoverage(all, true);
    // A test that draws has the grid looked at as it is drawn on.
    tested->script.setStrict(true);
    // A test goes the same way every time: what it leaves to chance
    // (a generator given no seed) falls as it fell before.
    tested->script.setEntropySeed(0);
    tested->store = storeForTest();
    tested->script.setStoreDir(tested->store);
    NoxVM *vm = tested->script.prepare(std::filesystem::path(std::u8string(file, file + std::strlen(file))));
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
