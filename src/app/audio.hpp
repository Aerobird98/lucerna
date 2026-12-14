// Sounds: short WAV files, played over one another through SDL.
//
// The device is opened at the first sound; where there is none (a test
// run, a machine without sound) every sound is silently left out.
#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <unordered_map>
#include <vector>

namespace lucerna {

class Audio {
   public:
    Audio() = default;
    ~Audio();
    Audio(const Audio &) = delete;
    Audio &operator=(const Audio &) = delete;

    // Plays the file (a name as SDL takes it, UTF-8), as loud as volume,
    // 0 to 1. A file that cannot be read as a WAV is left out, and said so
    // once on stderr.
    void play(const std::string &file, double volume);
    // Every frame: lets go of the sounds that have ended.
    void update();

   private:
    struct Clip {
        SDL_AudioSpec spec{};
        Uint8 *data = nullptr;
        Uint32 length = 0;
    };

    bool open();

    SDL_AudioDeviceID device_ = 0;
    bool tried_ = false;
    std::unordered_map<std::string, Clip> clips_;
    std::vector<SDL_AudioStream *> playing_;
};

}  // namespace lucerna
