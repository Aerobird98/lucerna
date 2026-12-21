// The sounds, without the program around them: a device that is not there
// when the first sound is asked for, and is a moment later.
#include <SDL3/SDL.h>

#include <cstdlib>
#include <iostream>
#include <string>

#include "../../src/app/audio.hpp"

using namespace lucerna;

static int failures = 0;

static void expect(bool condition, const char *what) {
    if (condition) return;
    std::cerr << "FAILED: " << what << "\n";
    failures++;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        std::cerr << "usage: audio_test WAV\n";
        return 2;
    }
    std::string file = argv[1];
    Audio audio(diskReader());

    // No such driver: there is no device, as on a phone that gives none
    // just now. The sound is left out; the loop is kept in mind.
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "no-such-driver");
    audio.play(file, 1);
    audio.loop(file, 0.5, 0);
    audio.update();
    expect(audio.looping() == 1, "a loop asked for with no device is kept");
    expect(audio.sounding() == 0, "and plays on nothing");

    // The device is there now, but is not asked for again every frame.
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    audio.update();
    expect(audio.sounding() == 0, "the device is not asked for again at once");
    SDL_Delay(1100);
    audio.update();
    expect(audio.sounding() == 1, "the loop plays once the device is there");
    audio.play(file, 1);

    // Ended like any other.
    audio.loop(file, 0, 0);
    audio.update();
    expect(audio.looping() == 0, "a loop at no volume is over");

    if (failures > 0) return 1;
    std::cout << "audio_test: ok\n";
    return 0;
}
