#include "proofs.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <system_error>
#include <vector>

#include "../core/disk.hpp"

namespace lucerna {

// In a game's store, under names a game cannot give its own files (they
// begin with a dot).
constexpr const char *kBox = ".box";
constexpr const char *kProofs = ".proofs";
constexpr std::size_t kProofsKept = 10;

void configure(Script &script, const Options &options) {
    script.setStepLimit(kStepLimit);
    if (!options.coverage.empty()) {
        script.setCoverage(options.coverage);
    } else if (const char *all = std::getenv("LUCERNA_COVERAGE")) {
        script.setCoverage(all, true);
    }
}

bool Replay::open(const Options &options) {
    if (options.replay.empty()) return true;
    std::string text;
    std::string why = "cannot read it";
    if (readWhole(options.replay, text)) proof = Proof::read(text, why);
    if (!proof) {
        std::cerr << "lucerna: " << options.replay.string() << ": " << why << "\n";
        return false;
    }
    if (proof->version != LUCERNA_VERSION) {
        std::cerr << "lucerna: the proof is of " << proof->version << ", this is " << LUCERNA_VERSION
                  << ": it may not go the same way\n";
    }
    store = TempFolder("lucerna-replay");
    if (store.path().empty()) {
        std::cerr << "lucerna: no folder can be made for what the proof has saved\n";
        return false;
    }
    for (const auto &[name, bytes] : proof->files) writeWhole(store.path() / name, bytes);
    return true;
}

void BlackBox::begin(const std::filesystem::path &store, const std::string &game, const Script &script) {
    store_ = store;
    game_ = game;
    std::error_code error;
    if (std::filesystem::exists(store / kBox, error)) {
        std::filesystem::path before = store / kProofs / (game + "-before.proof");
        std::filesystem::create_directories(store / kProofs, error);
        std::filesystem::rename(store / kBox, before, error);
        std::string bytes, why;
        std::optional<Proof> left = readWhole(before, bytes) ? Proof::read(bytes, why) : std::nullopt;
        if (left && !left->error.empty()) {
            crash_ = left->error;
            proof_ = before;
        }
    }
    if (recorder_.begin(store / kBox, LUCERNA_VERSION, game, script.entropySeed(), store)) recorder_.catchCrashes();
}

void BlackBox::failed(const Script &script) {
    proof_.clear();
    char stamp[32] = "";
    std::time_t now = std::time(nullptr);
    if (const std::tm *at = std::localtime(&now)) std::strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", at);
    std::filesystem::path file = store_ / kProofs / (game_ + "-" + stamp + ".proof");
    if (!recorder_.proof(script.error(), script.report(), file)) return;
    proof_ = file;
    std::vector<std::filesystem::path> kept = filesIn(store_ / kProofs);
    std::erase_if(kept, [&](const std::filesystem::path &one) { return one.extension() != ".proof" || !one.stem().string().starts_with(game_ + "-2"); });
    std::error_code error;
    for (std::size_t i = 0; i + kProofsKept < kept.size(); i++) std::filesystem::remove(kept[i], error);
}

}  // namespace lucerna
