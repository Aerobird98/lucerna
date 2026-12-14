#include "audio.hpp"

#include <iostream>

namespace lucerna {

namespace {

// Sounds at once, at the most: one more takes the place of the oldest.
constexpr size_t kVoices = 16;

}  // namespace

Audio::~Audio() {
    for (SDL_AudioStream *stream : playing_) SDL_DestroyAudioStream(stream);
    if (device_ != 0) SDL_CloseAudioDevice(device_);
    for (auto &[name, clip] : clips_) SDL_free(clip.data);
    if (tried_) SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

bool Audio::open() {
    if (tried_) return device_ != 0;
    tried_ = true;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
    device_ = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
    return device_ != 0;
}

void Audio::play(const std::string &file, double volume) {
    if (!open()) return;
    auto found = clips_.find(file);
    if (found == clips_.end()) {
        Clip clip;
        if (!SDL_LoadWAV(file.c_str(), &clip.spec, &clip.data, &clip.length)) {
            std::cerr << "sound " << file << ": " << SDL_GetError() << "\n";
            clip.data = nullptr;
            clip.length = 0;
        }
        found = clips_.emplace(file, clip).first;
    }
    const Clip &clip = found->second;
    if (clip.data == nullptr) return;
    if (playing_.size() >= kVoices) {
        SDL_DestroyAudioStream(playing_.front());
        playing_.erase(playing_.begin());
    }
    // A stream a sound: SDL turns it into what the device plays and mixes
    // those bound to it.
    SDL_AudioStream *stream = SDL_CreateAudioStream(&clip.spec, nullptr);
    if (stream == nullptr) return;
    SDL_SetAudioStreamGain(stream, static_cast<float>(volume));
    if (!SDL_BindAudioStream(device_, stream) ||
        !SDL_PutAudioStreamData(stream, clip.data, static_cast<int>(clip.length)) ||
        !SDL_FlushAudioStream(stream)) {
        SDL_DestroyAudioStream(stream);
        return;
    }
    playing_.push_back(stream);
}

void Audio::update() {
    std::erase_if(playing_, [](SDL_AudioStream *stream) {
        if (SDL_GetAudioStreamQueued(stream) > 0) return false;
        SDL_DestroyAudioStream(stream);
        return true;
    });
}

}  // namespace lucerna
