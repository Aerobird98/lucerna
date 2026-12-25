#include <algorithm>

#include "../core/disk.hpp"
#include "args.hpp"
#include "nox.h"
#include "script.hpp"

namespace lucerna {

// The sound module: short sounds, WAV files beside the main script. The
// host plays them (see setSoundPlayer); here a name is checked once.
struct Script::Sound {
    // The file the first argument names, checked to be there; false with an
    // error.
    static bool file(NoxVM *vm, std::string &name) {
        Script &script = of(vm);
        std::string_view text = textArg(vm, 1);
        if (nox_has_error(vm)) return false;
        std::filesystem::path path = script.root_ / std::string(text);
        name = textOf(path.generic_u8string());
        if (!script.sounds_.contains(name)) {
            std::string bytes;
            if (path.extension() != ".wav") {
                nox_error_kind(vm, "argument", "a sound must be a .wav file");
                return false;
            }
            if (!script.read(path, bytes)) {
                nox_error_kind(vm, "argument", "no sound file %s", name.c_str());
                return false;
            }
            script.sounds_.insert(name);
        }
        return true;
    }

    // sound.play(name, volume?): plays the file, as loud as volume (0 to 1,
    // 1 if left out) of the volume of all.
    static int play(NoxVM *vm, int) {
        Script &script = of(vm);
        std::string name;
        if (!file(vm, name)) return 0;
        double volume = nox_opt_number(vm, 2, 1);
        if (nox_has_error(vm)) return 0;
        volume = std::clamp(volume, 0.0, 1.0) * script.volume_;
        if (script.player_ && volume > 0) script.player_(name, volume);
        return 0;
    }

    // sound.volume(volume?): sets how loud all sounds are from now on (0 to
    // 1, 0 is silence), if given; the volume as it is.
    static int volume(NoxVM *vm, int) {
        Script &script = of(vm);
        if (given(vm, 1)) {
            double volume = nox_check_number(vm, 1);
            if (nox_has_error(vm)) return 0;
            script.volume_ = std::clamp(volume, 0.0, 1.0);
            // The loops that play are as loud as all else from now on.
            if (script.looper_) {
                for (auto &[name, asked] : script.loops_) script.looper_(name, asked * script.volume_, 0);
            }
        }
        nox_push_number(vm, script.volume_);
        return 1;
    }

    // sound.loop(name, volume?, fade?): plays the file again and again, as
    // loud as volume, getting there in fade seconds (1 if left out); for one
    // that plays already, only how loud it is changes.
    static int loop(NoxVM *vm, int) {
        Script &script = of(vm);
        std::string name;
        if (!file(vm, name)) return 0;
        double volume = nox_opt_number(vm, 2, 1);
        double fade = nox_opt_number(vm, 3, 1);
        if (nox_has_error(vm)) return 0;
        volume = std::clamp(volume, 0.0, 1.0);
        if (volume > 0) {
            script.loops_[name] = volume;
        } else {
            script.loops_.erase(name);
        }
        if (script.looper_) script.looper_(name, volume * script.volume_, std::max(fade, 0.0));
        return 0;
    }

    // sound.stop(name?, fade?): ends the loop of that file, fading for fade
    // seconds (1 if left out); every loop with no name (or nil).
    static int stop(NoxVM *vm, int) {
        Script &script = of(vm);
        std::string name;
        if (given(vm, 1) && !file(vm, name)) return 0;
        double fade = nox_opt_number(vm, 2, 1);
        if (nox_has_error(vm)) return 0;
        if (name.empty()) {
            script.loops_.clear();
        } else {
            script.loops_.erase(name);
        }
        if (script.looper_) script.looper_(name, 0, std::max(fade, 0.0));
        return 0;
    }
};

const NoxFunction Script::kSound[] = {
    {"play", Sound::play, 1, 2},
    {"volume", Sound::volume, 0, 1},
    {"loop", Sound::loop, 1, 3},
    {"stop", Sound::stop, 0, 2},
    {nullptr, nullptr, 0, 0},
};

}  // namespace lucerna
