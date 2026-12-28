// Runs the tests of the engine: those in C++ (test.hpp), then the scripts in
// tests/engine/scripts and the steps of the tutorial in tests/tutorial.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "core/grid.hpp"
#include "script/script.hpp"
#include "script/tape.hpp"
#include "test.hpp"

using namespace lucerna;
namespace fs = std::filesystem;

static bool readFile(const fs::path &path, std::string &out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    std::ostringstream text;
    text << file.rdbuf();
    out = text.str();
    // Files from a Windows checkout may have CRLF line ends.
    out.erase(std::remove(out.begin(), out.end(), '\r'), out.end());
    return true;
}

constexpr double kFrame = 1.0 / 60;

// A script test is name.nox, run as a game's main script. Then the engine
// runs one frame (update with 1/60 of a second, draw) and, for each line
// of name.keys if there is one, gives the script that key ("click x y
// button", "hover x y", "leave", "hold x y", "dragging fromX fromY x y",
// "drag fromX fromY x y" and "slide x y" are the mouse or a finger, "display
// width height density touch platform" is where the grid is shown) and runs
// another frame. Afterwards:
//   - name.grid, if present, must equal the glyphs of the grid;
//   - name.error, if present, must be found in the script's error, and
//     the script must have failed; without it, it must not have failed.
static void runScript(const fs::path &path) {
    Grid grid;
    Script script(grid);
    script.setEcho(false);
    script.setStepLimit(10'000'000);
    fs::path store = fs::temp_directory_path() / "lucerna-test-store";
    fs::remove_all(store);
    script.setStoreDir(store);
    script.load(path);
    script.update(kFrame);
    script.draw();

    std::string keys;
    if (readFile(fs::path(path).replace_extension(".keys"), keys)) {
        std::istringstream lines(keys);
        std::string line;
        while (std::getline(lines, line)) {
            if (line.empty()) continue;
            // A line of a tape, else a key's name alone; a frame after each.
            if (!tape::feed(script, line)) script.key(line);
            if (line.rfind("frame ", 0) != 0) {
                script.update(kFrame);
                script.draw();
            }
        }
    }

    std::string name = path.filename().string();
    std::string expectedError;
    if (readFile(fs::path(path).replace_extension(".error"), expectedError)) {
        while (!expectedError.empty() && expectedError.back() == '\n') expectedError.pop_back();
        if (!script.failed() || script.error().find(expectedError) == std::string::npos) {
            std::cerr << name << ": expected an error with\n  " << expectedError << "\ngot\n  "
                      << (script.failed() ? script.error() : "no error\n");
            failures++;
        }
    } else if (script.failed()) {
        std::cerr << name << ": failed:\n"
                  << script.error();
        failures++;
        return;
    }

    std::string expectedGrid;
    if (readFile(fs::path(path).replace_extension(".grid"), expectedGrid) && grid.text() != expectedGrid) {
        std::cerr << name << ": the grid is\n"
                  << grid.text() << "--- but should be\n"
                  << expectedGrid << "---\n";
        failures++;
    }
}

int main(int argc, char **argv) {
    if (argc < 2) {
        std::cerr << "usage: lucerna_test SCRIPTS...\n";
        return 2;
    }
    scripts = argv[1];
    for (auto *test : tests()) test();

    int ran = 0;
    // Each argument is a folder of script tests: tests/engine/scripts, and the
    // steps of the tutorial (tests/tutorial, docs/tutorial.md).
    for (int i = 1; i < argc; i++) {
        std::vector<fs::path> paths;
        for (const auto &entry : fs::directory_iterator(argv[i])) {
            if (entry.path().extension() == ".nox") paths.push_back(entry.path());
        }
        std::sort(paths.begin(), paths.end());
        for (const fs::path &path : paths) {
            runScript(path);
            ran++;
        }
    }

    if (failures > 0) {
        std::cerr << failures << " failed\n";
        return 1;
    }
    std::cout << tests().size() << " tests and " << ran << " script tests passed\n";
    return 0;
}
