// Sounds: short WAV files, played over one another through SDL.
//
// The device is opened at the first sound. Where there is none (a test
// run, a machine without sound, a phone that gives none just now) a sound
// is silently left out, a loop is kept in mind, and the device is asked
// for again about once a second: once it is there, the loops play.
#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <unordered_map>
#include <vector>

#include "files.hpp"

namespace lucerna {

class Audio {
   public:
    // Sounds are read through the game's reader (files.hpp).
    explicit Audio(Reader read) : read_(std::move(read)) {}
    ~Audio();
    Audio(const Audio &) = delete;
    Audio &operator=(const Audio &) = delete;

    // Plays the file (a name as SDL takes it, UTF-8), as loud as volume,
    // 0 to 1. A file that cannot be read as a WAV is left out, and said so
    // once on stderr.
    void play(const std::string &file, double volume);
    // Plays the file again and again, or changes how loud it is if it
    // plays already; the volume gets there in fade seconds. A volume of 0
    // ends it once it has faded. An empty name means every loop.
    void loop(const std::string &file, double volume, double fade);
    // Every frame: lets go of the sounds that have ended, and keeps the
    // loops fed and fading. True while one fades.
    bool update();
    // How many loops have a device to play on, of how many there are: for
    // the tests.
    size_t sounding() const;
    size_t looping() const { return loops_.size(); }

   private:
    Reader read_;
    struct Clip {
        SDL_AudioSpec spec{};
        Uint8 *data = nullptr;
        Uint32 length = 0;
    };

    struct Loop {
        SDL_AudioStream *stream = nullptr;  // None while there is no device.
        const Clip *clip = nullptr;
        double gain = 0;    // As loud as it is now,
        double target = 0;  // as loud as it is to be,
        double speed = 0;   // and how much nearer it gets a second.
    };

    bool open();
    const Clip *clip(const std::string &file);
    // Gives a loop its stream, if there is a device; false if not yet.
    bool attach(Loop &loop);
    void feed(Loop &loop);

    SDL_AudioDeviceID device_ = 0;
    bool started_ = false;  // Whether SDL's audio is, to be quit at the end.
    bool told_ = false;     // Whether the lack of a device was said.
    Uint64 next_ = 0;       // When to ask for the device again, in milliseconds.
    std::unordered_map<std::string, Clip> clips_;
    std::vector<SDL_AudioStream *> playing_;
    std::unordered_map<std::string, Loop> loops_;
    Uint64 last_ = 0;  // When update last ran, in milliseconds.
};

}  // namespace lucerna
