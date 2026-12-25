#include "dialogs.hpp"

#include <SDL3/SDL.h>

#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "../core/disk.hpp"
#include "../pack/pack.hpp"
#include "files.hpp"
#include "source.hpp"

namespace lucerna {

// A package the user chose in the system's file dialog joins the games:
// it is copied into the user's folder of them, under its own name (or
// its file's, if it tells none). SDL may call this on a thread of its own;
// it touches nothing but files.
static void addChosen(void *, const char *const *files, int) {
    if (files == nullptr) {
        std::cerr << "lucerna: " << SDL_GetError() << "\n";
        return;
    }
    for (; *files != nullptr; files++) {
        std::string bytes;
        std::string error;
        if (!diskReader()(*files, bytes)) continue;
        std::optional<Package> package = Package::open(bytes, error);
        if (!package) {
            std::cerr << "lucerna: " << *files << ": " << error << "\n";
            continue;
        }
        std::string name = package->info().name;
        if (name.empty()) name = parseInfo("name: " + std::filesystem::path(*files).stem().string()).name;
        if (name.empty()) name = "game";
        std::filesystem::path folder = gamesFolder();
        if (!folder.empty()) writeWhole(folder / (name + kPackageExtension), bytes);
    }
}

// A proof the user chose a place for in the system's dialog is written
// there (on Android, a place of the storage framework: SDL_IOFromFile
// reads its content URI). SDL may call this on a thread of its own; it
// touches nothing but the proof it was given.
static void saveChosen(void *bytes, const char *const *files, int) {
    std::unique_ptr<std::string> proof(static_cast<std::string *>(bytes));
    if (files == nullptr || *files == nullptr) return;  // Not chosen.
    SDL_IOStream *out = SDL_IOFromFile(*files, "wb");
    if (out == nullptr || SDL_WriteIO(out, proof->data(), proof->size()) != proof->size()) {
        std::cerr << "lucerna: cannot save the proof: " << SDL_GetError() << "\n";
    }
    if (out != nullptr) SDL_CloseIO(out);
}

void askWhereToSave(SDL_Window *window, const std::filesystem::path &proof) {
    std::string bytes;
    if (!readWhole(proof, bytes)) return;
    static const SDL_DialogFileFilter filters[] = {{"Lucerna proofs", "proof"}};
    std::string name = proof.filename().string();
    SDL_ShowSaveFileDialog(saveChosen, new std::string(std::move(bytes)), window, filters, 1, name.c_str());
}

void askForGame(SDL_Window *window) {
    static const SDL_DialogFileFilter filters[] = {{"Lucerna games", "lucerna"}, {"All files", "*"}};
    SDL_ShowOpenFileDialog(addChosen, nullptr, window, filters, 2, nullptr, true);
}

}  // namespace lucerna
