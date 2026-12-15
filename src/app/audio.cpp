#include "audio.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace lucerna {

namespace {

// Sounds at once, at the most: one more takes the place of the oldest.
constexpr size_t kVoices = 16;
// A loop is fed its file at the most this many times a frame.
constexpr int kRefills = 64;

}  // namespace

Audio::~Audio() {
    for (SDL_AudioStream *stream : playing_) SDL_DestroyAudioStream(stream);
    for (auto &[name, loop] : loops_) SDL_DestroyAudioStream(loop.stream);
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

const Audio::Clip *Audio::clip(const std::string &file) {
    auto found = clips_.find(file);
    if (found == clips_.end()) {
        Clip clip;
        std::string bytes;
        bool read = read_(file, bytes);
        if (!read) SDL_SetError("no such file");
        if (!read || !SDL_LoadWAV_IO(streamOf(bytes), true, &clip.spec, &clip.data, &clip.length)) {
            std::cerr << "sound " << file << ": " << SDL_GetError() << "\n";
            clip.data = nullptr;
            clip.length = 0;
        }
        found = clips_.emplace(file, clip).first;
    }
    return found->second.data == nullptr || found->second.length == 0 ? nullptr : &found->second;
}

void Audio::play(const std::string &file, double volume) {
    if (!open()) return;
    const Clip *known = clip(file);
    if (known == nullptr) return;
    const Clip &clip = *known;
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

// Keeps about a second of a loop waiting to be played: the file again,
// as often as that takes.
void Audio::feed(Loop &loop) {
    SDL_AudioSpec to{};
    if (!SDL_GetAudioStreamFormat(loop.stream, nullptr, &to)) return;
    int second = static_cast<int>(SDL_AUDIO_FRAMESIZE(to)) * to.freq;
    for (int i = 0; i < kRefills && SDL_GetAudioStreamQueued(loop.stream) < second; i++) {
        if (!SDL_PutAudioStreamData(loop.stream, loop.clip->data, static_cast<int>(loop.clip->length))) return;
    }
}

void Audio::loop(const std::string &file, double volume, double fade) {
    if (file.empty()) {
        for (auto &[name, loop] : loops_) {
            loop.target = volume;
            loop.speed = fade > 0 ? std::abs(loop.target - loop.gain) / fade : 0;
        }
        return;
    }
    auto found = loops_.find(file);
    if (found == loops_.end()) {
        if (volume <= 0 || !open()) return;
        const Clip *known = clip(file);
        if (known == nullptr) return;
        Loop loop;
        loop.clip = known;
        loop.stream = SDL_CreateAudioStream(&known->spec, nullptr);
        if (loop.stream == nullptr) return;
        loop.gain = fade > 0 ? 0 : volume;
        SDL_SetAudioStreamGain(loop.stream, static_cast<float>(loop.gain));
        if (!SDL_BindAudioStream(device_, loop.stream)) {
            SDL_DestroyAudioStream(loop.stream);
            return;
        }
        feed(loop);
        found = loops_.emplace(file, loop).first;
    }
    Loop &loop = found->second;
    loop.target = volume;
    loop.speed = fade > 0 ? std::abs(loop.target - loop.gain) / fade : 0;
}

void Audio::update() {
    Uint64 now = SDL_GetTicks();
    double seconds = last_ == 0 ? 0 : static_cast<double>(now - last_) / 1000.0;
    last_ = now;
    std::erase_if(loops_, [&](auto &entry) {
        Loop &loop = entry.second;
        if (loop.gain != loop.target) {
            double step = loop.speed > 0 ? loop.speed * seconds : 1;
            loop.gain = loop.gain < loop.target ? std::min(loop.target, loop.gain + step) : std::max(loop.target, loop.gain - step);
            SDL_SetAudioStreamGain(loop.stream, static_cast<float>(loop.gain));
        }
        if (loop.gain <= 0 && loop.target <= 0) {
            SDL_DestroyAudioStream(loop.stream);
            return true;
        }
        feed(loop);
        return false;
    });
    std::erase_if(playing_, [](SDL_AudioStream *stream) {
        if (SDL_GetAudioStreamQueued(stream) > 0) return false;
        SDL_DestroyAudioStream(stream);
        return true;
    });
}

}  // namespace lucerna
