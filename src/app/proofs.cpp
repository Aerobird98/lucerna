#include "proofs.hpp"

#include <algorithm>
#include <chrono>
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

Replay::~Replay() {
    std::error_code failed;
    if (!store.empty()) std::filesystem::remove_all(store, failed);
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
    auto now = std::chrono::steady_clock::now().time_since_epoch().count();
    store = std::filesystem::temp_directory_path() / ("lucerna-replay-" + std::to_string(now));
    std::error_code failed;
    std::filesystem::create_directories(store, failed);
    for (const auto &[name, bytes] : proof->files) writeWhole(store / name, bytes);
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
    std::error_code error;
    std::vector<std::filesystem::path> kept;
    for (const auto &entry : std::filesystem::directory_iterator(store_ / kProofs, error)) {
        if (entry.path().extension() == ".proof" && entry.path().stem().string().rfind(game_ + "-2", 0) == 0) {
            kept.push_back(entry.path());
        }
    }
    std::sort(kept.begin(), kept.end());
    for (std::size_t i = 0; i + kProofsKept < kept.size(); i++) std::filesystem::remove(kept[i], error);
}

}  // namespace lucerna
