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

// A number on its way to another, evenly: how loud a loop is, how high.
struct Slide {
    double now = 0;
    double target = 0;
    double speed = 0;  // How much nearer it gets a second; 0 is at once.

    void to(double value, double seconds);
    // So many seconds went by: whether it moved.
    bool step(double seconds);
};

class Audio {
   public:
    // Sounds are read through the game's reader (files.hpp).
    explicit Audio(Reader read) : read_(std::move(read)) {}
    ~Audio();
    Audio(const Audio &) = delete;
    Audio &operator=(const Audio &) = delete;

    // Plays the file (a name as SDL takes it, UTF-8), as loud as volume,
    // 0 to 1, and so many times as high, and as fast, as pitch says. A
    // file that cannot be read as a WAV is left out, and said so once on
    // stderr.
    void play(const std::string &file, double volume, double pitch);
    // Plays the file again and again, or changes how loud and how high it
    // is if it plays already; both get there in fade seconds. A volume of
    // 0 ends it once it has faded, as high as it is. An empty name means
    // every loop.
    void loop(const std::string &file, double volume, double fade, double pitch);
    // Every frame: lets go of the sounds that have ended, and keeps the
    // loops fed and fading. True while one is on its way to be louder,
    // quieter, higher or lower.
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
        Slide gain;
        Slide pitch;
    };

    bool open();
    const Clip *clip(const std::string &file);
    // A stream that the device plays, so loud and so high, for a clip to be
    // put into; null if there can be none.
    SDL_AudioStream *stream(const Clip &clip, double volume, double pitch) const;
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
