#include <utility>

#include "nox.h"
#include "script.hpp"

namespace lucerna {

namespace {

using Place = std::pair<std::string, int>;  // A chunk, and a byte in it.

// What a check learns of the names of the scripts it compiled, to tell
// what a module exports that no script uses.
struct Uses {
    std::map<Place, NoxName> exports;           // The keys of the maps modules return.
    std::set<Place> used;                       // The declarations names stand for.
    std::set<Place> fields;                     // Where a field of a module is named.
    std::map<Place, std::string> imports;       // Each import's declaration, and its module.
    std::vector<std::pair<Place, Place>> bare;  // Where a variable's name ends, and its declaration.
    std::set<std::string> tests;                // Their walks over a module are no uses of it all.
    std::set<std::string> declaring;            // Chunks that declare a variable: not a bare table.

    static void tell(NoxVM *, const NoxName *name, void *data) {
        Uses &uses = *static_cast<Uses *>(data);
        bool declares = name->declChunk != nullptr && std::string_view(name->chunk) == name->declChunk &&
                        name->offset == name->declOffset;
        if (name->kind == NOX_NAME_VARIABLE && declares) {
            uses.declaring.insert(name->chunk);
            if (name->module != nullptr) uses.imports.emplace(Place{name->chunk, name->offset}, name->module);
        }
        if (name->kind == NOX_NAME_FIELD) {
            if (declares) {
                uses.exports.emplace(Place{name->chunk, name->offset}, *name);
                return;
            }
            uses.fields.insert({name->chunk, name->offset});
            if (name->declChunk != nullptr) uses.used.insert({name->declChunk, name->declOffset});
        } else if (name->kind == NOX_NAME_VARIABLE && name->declChunk != nullptr && !declares &&
                   uses.tests.count(name->chunk) == 0) {
            // Of an import, a field named right after it (`items.KINDS`)
            // is all of the module that is used; else the module itself
            // goes somewhere, and any of its fields may be read there.
            uses.bare.push_back({{name->chunk, name->offset + name->length + 1}, {name->declChunk, name->declOffset}});
        }
    }
};

}  // namespace

bool Script::check(const std::filesystem::path &main, const std::vector<std::filesystem::path> &tests,
                   const std::vector<std::filesystem::path> &tools, const std::function<bool(const std::string &)> &own) {
    std::string source;
    if (!open(main, source)) return false;
    std::string chunk = main.filename().string();
    // A check reports what it finds through the error callback, so a
    // clean check leaves error_ empty.
    Uses uses;
    std::set<std::string> found;
    found_ = &found;
    bool clean = nox_check_names(vm_, chunk.c_str(), source.c_str(), Uses::tell, &uses);
    // What else uses the modules; the mistakes in it are told if it is [ours].
    auto look = [&](const std::filesystem::path &file, bool ours) {
        std::string text;
        if (!read(file, text)) {
            if (ours) error_ += "Cannot read " + file.string() + "\n";
            return !ours;
        }
        const std::string name = file.filename().string();
        uses.tests.insert(name);
        const bool echo = std::exchange(echo_, echo_ && ours);
        aside_ = !ours;
        const bool fine = nox_check_names(vm_, name.c_str(), text.c_str(), Uses::tell, &uses);
        aside_ = false;
        echo_ = echo;
        return fine || !ours;
    };
    for (const std::filesystem::path &test : tests) clean = look(test, true) && clean;
    for (const std::filesystem::path &tool : tools) look(tool, false);
    std::set<std::string> escaped;
    for (const auto &[end, declared] : uses.bare) {
        auto module = uses.imports.find(declared);
        if (module != uses.imports.end() && uses.fields.count(end) == 0) escaped.insert(module->second);
    }
    // Only the game's own modules: the engine's serve every game, and those of
    // its base another one. A module that is no more than the table it returns
    // (palette.nox: no variable, no function) is read as a whole, like a file
    // of data.
    for (const auto &[place, name] : uses.exports) {
        auto file = files_.find(place.first);
        if (file == files_.end() || file->second.starts_with("lib/") || !own(file->second) || place.first == chunk) continue;
        if (uses.declaring.count(place.first) == 0) continue;
        if (escaped.count(place.first) != 0 || uses.used.count(place) != 0) continue;
        std::string text;
        if (!read(file->second, text)) continue;
        std::string message = "Module '" + place.first + "' exports '" + text.substr(name.offset, name.length) +
                              "', which no script uses.";
        tell(NOX_ERROR_WARNING, place.first.c_str(), name.line, message.c_str());
    }
    found_ = nullptr;
    return clean && !failed();
}

}  // namespace lucerna
