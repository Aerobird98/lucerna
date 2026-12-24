// The arguments of the program, read (options.hpp).
#include <cstdlib>
#include <string>

#include "options.hpp"

namespace lucerna {

bool parseArgs(int argc, char **argv, Options &options) {
    bool haveMain = false;
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--frames" && i + 1 < argc) {
            options.frames = std::strtol(argv[++i], nullptr, 10);
        } else if (arg == "--profile") {
            options.profile = true;
        } else if (arg == "--coverage" && i + 1 < argc) {
            options.coverage = argv[++i];
        } else if (arg == "--debug") {
            options.debug = true;
        } else if (arg == "--store" && i + 1 < argc) {
            options.store = argv[++i];
        } else if ((arg == "--replay" || arg == "--proof") && i + 1 < argc) {
            options.replay = argv[++i];
            options.proofOnly = arg == "--proof";
        } else if (arg == "--monkey" && i + 1 < argc) {
            options.monkey = std::strtoull(argv[++i], nullptr, 10);
        } else if (arg == "--text") {
            options.text = true;
        } else if (arg == "--plain") {
            options.plain = true;
        } else if (arg == "--screens" && i + 1 < argc) {
            options.screens = argv[++i];
        } else if (arg == "--picture" && i + 1 < argc) {
            options.picture = argv[++i];
        } else if (arg == "--font-picture" && i + 1 < argc) {
            options.fontPicture = argv[++i];
        } else if (!arg.empty() && arg[0] != '-' && !haveMain) {
            options.main = arg;
            options.named = true;
            haveMain = true;
        } else {
            return false;
        }
    }
    return true;
}

}  // namespace lucerna
