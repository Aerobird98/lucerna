#include <algorithm>

#include "args.hpp"
#include "nox.h"
#include "script.hpp"

namespace lucerna {

// The sound module: short sounds, WAV files beside the main script. The
// host plays them (see setSoundPlayer); here a name is checked once.
struct Script::Sound {
    // How many times as high as it is a sound may be made, and one part of that.
    static constexpr double kHighest = 100;
    // The pitch an argument asks for, 1 if left out.
    static double pitch(NoxVM *vm, int arg) { return std::clamp(nox_opt_number(vm, arg, 1), 1 / kHighest, kHighest); }

    // The path of the file the first argument names, which is looked for once;
    // empty with the error raised if there is none.
    static std::string file(NoxVM *vm) {
        Script &script = of(vm);
        const std::string name(textArg(vm, 1));
        if (nox_has_error(vm)) return "";
        std::string &path = script.sounds_[name];
        std::string bytes;
        if (path.empty()) path = script.fileArg(1, name, ".wav", bytes);
        return path;
    }

    // sound.play(name, volume?, pitch?): plays the file, as loud as volume (0
    // to 1, 1 if left out) of the volume of all, and pitch times as high and
    // as fast (1 if left out).
    static int play(NoxVM *vm, int) {
        Script &script = of(vm);
        const std::string path = file(vm);
        const double volume = std::clamp(nox_opt_number(vm, 2, 1), 0.0, 1.0) * script.volume_;
        const double high = pitch(vm, 3);
        if (nox_has_error(vm)) return 0;
        if (script.player_ && volume > 0) script.player_(path, volume, high);
        return 0;
    }

    // sound.volume(volume?): sets how loud all sounds are from now on (0 to
    // 1, 0 is silence), if given; the volume as it is.
    static int volume(NoxVM *vm, int) {
        Script &script = of(vm);
        if (given(vm, 1)) {
            const double volume = nox_check_number(vm, 1);
            if (nox_has_error(vm)) return 0;
            script.volume_ = std::clamp(volume, 0.0, 1.0);
            // The loops that play are as loud as all else from now on.
            if (script.looper_) {
                for (const auto &[path, asked] : script.loops_) script.looper_(path, asked.volume * script.volume_, 0, asked.pitch);
            }
        }
        pushValue(vm, script.volume_);
        return 1;
    }

    // sound.loop(name, volume?, fade?, pitch?): plays the file again and
    // again, as loud as volume and pitch times as high, getting there in fade
    // seconds (1 if left out); for one that plays already, only these change.
    static int loop(NoxVM *vm, int) {
        Script &script = of(vm);
        const std::string path = file(vm);
        const double volume = std::clamp(nox_opt_number(vm, 2, 1), 0.0, 1.0);
        const double fade = std::max(nox_opt_number(vm, 3, 1), 0.0);
        const double high = pitch(vm, 4);
        if (nox_has_error(vm)) return 0;
        if (volume > 0) {
            script.loops_[path] = {volume, high};
        } else {
            script.loops_.erase(path);
        }
        if (script.looper_) script.looper_(path, volume * script.volume_, fade, high);
        return 0;
    }

    // sound.stop(name?, fade?): ends the loop of that file, fading for fade
    // seconds (1 if left out); every loop with no name (or nil).
    static int stop(NoxVM *vm, int) {
        Script &script = of(vm);
        const std::string path = given(vm, 1) ? file(vm) : "";
        const double fade = std::max(nox_opt_number(vm, 2, 1), 0.0);
        if (nox_has_error(vm)) return 0;
        if (path.empty()) {
            script.loops_.clear();
        } else {
            script.loops_.erase(path);
        }
        if (script.looper_) script.looper_(path, 0, fade, 1);
        return 0;
    }
};

const NoxFunction Script::kSound[] = {
    {"play", Sound::play, 1, 3},
    {"volume", Sound::volume, 0, 1},
    {"loop", Sound::loop, 1, 4},
    {"stop", Sound::stop, 0, 2},
    {nullptr, nullptr, 0, 0},
};

}  // namespace lucerna
