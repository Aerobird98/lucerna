#include "script.hpp"

#include <algorithm>

#include "args.hpp"
#include "nox.h"

namespace lucerna {

// The sound module: short sounds, WAV files beside the main script. The
// host plays them (see setSoundPlayer); here a name is checked once.

namespace {

// How many times as high as it is a sound may be made, and one part of that.
constexpr double kHighest = 100;

// The pitch an argument asks for, 1 if left out.
double pitchArg(NoxVM *vm, int at) { return std::clamp(nox_opt_number(vm, at, 1), 1 / kHighest, kHighest); }

}  // namespace

// The file an argument names, checked to be there; false with an error.
bool Script::soundFile(NoxVM *vm, int at, std::string &name) {
    std::string_view text = textArg(vm, at);
    if (nox_has_error(vm)) return false;
    std::filesystem::path path = root_ / std::string(text);
    std::u8string wide = path.generic_u8string();
    name.assign(reinterpret_cast<const char *>(wide.data()), wide.size());
    if (!sounds_.contains(name)) {
        std::string bytes;
        if (path.extension() != ".wav") {
            nox_error_kind(vm, "argument", "a sound must be a .wav file");
            return false;
        }
        if (!read(path, bytes)) {
            nox_error_kind(vm, "argument", "no sound file %s", name.c_str());
            return false;
        }
        sounds_.insert(name);
    }
    return true;
}

// sound.play(name, volume?, pitch?): plays the file, as loud as volume (0
// to 1, 1 if left out) of the volume of all, and pitch times as high and
// as fast (1 if left out).
int Script::soundPlay(NoxVM *vm, int) {
    Script &script = of(vm);
    std::string name;
    if (!script.soundFile(vm, 1, name)) return 0;
    double volume = nox_opt_number(vm, 2, 1);
    double pitch = pitchArg(vm, 3);
    if (nox_has_error(vm)) return 0;
    volume = std::clamp(volume, 0.0, 1.0) * script.volume_;
    if (script.player_ && volume > 0) script.player_(name, volume, pitch);
    return 0;
}

// sound.volume(volume?): sets how loud all sounds are from now on (0 to
// 1, 0 is silence), if given; the volume as it is.
int Script::soundVolume(NoxVM *vm, int argc) {
    Script &script = of(vm);
    if (argc >= 1 && !nox_is_nil(vm, 1)) {
        double volume = nox_check_number(vm, 1);
        if (nox_has_error(vm)) return 0;
        script.volume_ = std::clamp(volume, 0.0, 1.0);
        // The loops that play are as loud as all else from now on.
        if (script.looper_) {
            for (auto &[name, asked] : script.loops_) script.looper_(name, asked.volume * script.volume_, 0, asked.pitch);
        }
    }
    nox_push_number(vm, script.volume_);
    return 1;
}

// sound.loop(name, volume?, fade?, pitch?): plays the file again and
// again, as loud as volume and pitch times as high, getting there in fade
// seconds (1 if left out); for one that plays already, only these change.
int Script::soundLoop(NoxVM *vm, int) {
    Script &script = of(vm);
    std::string name;
    if (!script.soundFile(vm, 1, name)) return 0;
    double volume = nox_opt_number(vm, 2, 1);
    double fade = nox_opt_number(vm, 3, 1);
    double pitch = pitchArg(vm, 4);
    if (nox_has_error(vm)) return 0;
    volume = std::clamp(volume, 0.0, 1.0);
    if (volume > 0) {
        script.loops_[name] = {volume, pitch};
    } else {
        script.loops_.erase(name);
    }
    if (script.looper_) script.looper_(name, volume * script.volume_, std::max(fade, 0.0), pitch);
    return 0;
}

// sound.stop(name?, fade?): ends the loop of that file, fading for fade
// seconds (1 if left out); every loop with no name (or nil).
int Script::soundStop(NoxVM *vm, int argc) {
    Script &script = of(vm);
    std::string name;
    if (argc >= 1 && !nox_is_nil(vm, 1) && !script.soundFile(vm, 1, name)) return 0;
    double fade = nox_opt_number(vm, 2, 1);
    if (nox_has_error(vm)) return 0;
    if (name.empty()) {
        script.loops_.clear();
    } else {
        script.loops_.erase(name);
    }
    if (script.looper_) script.looper_(name, 0, std::max(fade, 0.0), 1);
    return 0;
}

void Script::openSound() {
    static const NoxFunction functions[] = {
        {"play", soundPlay, 1, 3},
        {"volume", soundVolume, 0, 1},
        {"loop", soundLoop, 1, 4},
        {"stop", soundStop, 0, 2},
        {nullptr, nullptr, 0, 0},
    };
    nox_new_library(vm_, "sound", functions);
    nox_register_module(vm_, "sound");
}

}  // namespace lucerna
