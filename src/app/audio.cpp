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
// How long until a device that was not there is asked for again, in
// milliseconds.
constexpr Uint64 kRetry = 1000;

}  // namespace

void Slide::to(double value, double seconds) {
    target = value;
    speed = seconds > 0 ? std::abs(target - now) / seconds : 0;
}

bool Slide::step(double seconds) {
    if (now == target) return false;
    double way = speed > 0 ? speed * seconds : std::abs(target - now);
    now = now < target ? std::min(target, now + way) : std::max(target, now - way);
    return true;
}

Audio::~Audio() {
    for (SDL_AudioStream *stream : playing_) SDL_DestroyAudioStream(stream);
    for (auto &[name, loop] : loops_) {
        if (loop.stream != nullptr) SDL_DestroyAudioStream(loop.stream);
    }
    if (device_ != 0) SDL_CloseAudioDevice(device_);
    for (auto &[name, clip] : clips_) SDL_free(clip.data);
    if (started_) SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

bool Audio::open() {
    if (device_ != 0) return true;
    // Not for ever given up on: a phone may have no device to give when
    // the game starts and one a moment later. Asked again, but not every
    // frame.
    Uint64 now = SDL_GetTicks();
    if (now < next_) return false;
    next_ = now + kRetry;
    if (!started_) started_ = SDL_InitSubSystem(SDL_INIT_AUDIO);
    if (started_) device_ = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
    if (device_ == 0 && !told_) {
        told_ = true;
        std::cerr << "sound: " << SDL_GetError() << "\n";
    }
    return device_ != 0;
}

bool Audio::attach(Loop &loop) {
    if (loop.stream != nullptr) return true;
    if (!open()) return false;
    loop.stream = SDL_CreateAudioStream(&loop.clip->spec, nullptr);
    if (loop.stream == nullptr) return false;
    SDL_SetAudioStreamGain(loop.stream, static_cast<float>(loop.gain.now));
    SDL_SetAudioStreamFrequencyRatio(loop.stream, static_cast<float>(loop.pitch.now));
    if (!SDL_BindAudioStream(device_, loop.stream)) {
        SDL_DestroyAudioStream(loop.stream);
        loop.stream = nullptr;
        return false;
    }
    return true;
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

void Audio::play(const std::string &file, double volume, double pitch) {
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
    SDL_SetAudioStreamFrequencyRatio(stream, static_cast<float>(pitch));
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

void Audio::loop(const std::string &file, double volume, double fade, double pitch) {
    if (file.empty()) {
        for (auto &[name, loop] : loops_) loop.gain.to(volume, fade);
        return;
    }
    auto found = loops_.find(file);
    if (found == loops_.end()) {
        if (volume <= 0) return;
        const Clip *known = clip(file);
        if (known == nullptr) return;
        // Kept even with no device to play it on: update gives it its
        // stream once there is one.
        Loop loop;
        loop.clip = known;
        loop.gain.now = fade > 0 ? 0 : volume;
        loop.pitch.now = pitch;
        if (attach(loop)) feed(loop);
        found = loops_.emplace(file, loop).first;
    }
    found->second.gain.to(volume, fade);
    if (volume > 0) found->second.pitch.to(pitch, fade);
}

size_t Audio::sounding() const {
    return static_cast<size_t>(
        std::count_if(loops_.begin(), loops_.end(), [](const auto &entry) { return entry.second.stream != nullptr; }));
}

bool Audio::update() {
    Uint64 now = SDL_GetTicks();
    double seconds = last_ == 0 ? 0 : static_cast<double>(now - last_) / 1000.0;
    last_ = now;
    bool slides = false;
    std::erase_if(loops_, [&](auto &entry) {
        Loop &loop = entry.second;
        if (loop.gain.step(seconds)) {
            slides = true;
            if (loop.stream != nullptr) SDL_SetAudioStreamGain(loop.stream, static_cast<float>(loop.gain.now));
        }
        if (loop.pitch.step(seconds)) {
            slides = true;
            if (loop.stream != nullptr) SDL_SetAudioStreamFrequencyRatio(loop.stream, static_cast<float>(loop.pitch.now));
        }
        if (loop.gain.now <= 0 && loop.gain.target <= 0) {
            if (loop.stream != nullptr) SDL_DestroyAudioStream(loop.stream);
            return true;
        }
        if (attach(loop)) feed(loop);
        return false;
    });
    std::erase_if(playing_, [](SDL_AudioStream *stream) {
        if (SDL_GetAudioStreamQueued(stream) > 0) return false;
        SDL_DestroyAudioStream(stream);
        return true;
    });
    return slides;
}

}  // namespace lucerna
