// The arguments of the program, read (options.hpp).
#include "options.hpp"

#include <string>

#include "../core/number.hpp"

namespace lucerna {

bool parseArgs(int argc, char **argv, Options &options) {
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--frames" && i + 1 < argc) {
            std::optional<long> frames = numberIn<long>(argv[++i]);
            if (!frames) return false;
            options.frames = *frames;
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
            options.monkey = numberIn<std::uint64_t>(argv[++i]);
            if (!options.monkey) return false;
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
        } else if (!arg.empty() && arg[0] != '-' && !options.named) {
            options.main = arg;
            options.named = true;
        } else {
            return false;
        }
    }
    return true;
}

}  // namespace lucerna
