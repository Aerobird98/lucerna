#include <cmath>
#include <cstdint>
#include <string>

#include "../args.hpp"
#include "../script.hpp"
#include "parts.hpp"

namespace lucerna {

namespace {

constexpr const char *kRngTag = "rl.rng";

// rng->int(low, high): both included.
int rngInt(NoxVM *vm, int) {
    Rng *rng = rngArg(vm, 1);
    double low = nox_check_number(vm, 2);
    double high = nox_check_number(vm, 3);
    if (nox_has_error(vm)) return 0;
    constexpr double kLimit = 9007199254740992.0;
    if (low != std::floor(low) || high != std::floor(high) || std::abs(low) > kLimit || std::abs(high) > kLimit) {
        return nox_error_kind(vm, "argument", "rng->int takes whole numbers");
    }
    if (high < low) return nox_error_kind(vm, "argument", "rng->int: %g is above %g", low, high);
    nox_push_number(vm, static_cast<double>(rng->between(static_cast<std::int64_t>(low),
                                                         static_cast<std::int64_t>(high))));
    return 1;
}

int rngFloat(NoxVM *vm, int) {
    Rng *rng = rngArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    nox_push_number(vm, rng->unit());
    return 1;
}

// rng->chance(p): true with probability p (0 to 1).
int rngChance(NoxVM *vm, int) {
    Rng *rng = rngArg(vm, 1);
    double p = nox_check_number(vm, 2);
    if (nox_has_error(vm)) return 0;
    nox_push_bool(vm, rng->unit() < p);
    return 1;
}

// rng->pick(list): an item, nil for an empty list.
int rngPick(NoxVM *vm, int) {
    Rng *rng = rngArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    if (!nox_is_list(vm, 2)) return nox_error_kind(vm, "argument", "rng->pick takes a list");
    int length = nox_len(vm, 2);
    if (length == 0) return 0;
    nox_push_number(vm, static_cast<double>(rng->between(0, length - 1)));
    nox_get_index(vm, 2);
    return 1;
}

// rng->weighted(weights): a key of a list or a map of weights, picked in
// proportion to its weight (an index of a list); nil if no weight is above
// 0. One roll, so any table of frequencies is picked from the same way.
int rngWeighted(NoxVM *vm, int) {
    Rng *rng = rngArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    if (!nox_is_list(vm, 2) && !nox_is_map(vm, 2)) {
        return nox_error_kind(vm, "argument", "rng->weighted takes a list or a map");
    }
    double total = 0;
    int positive = 0;
    nox_push_nil(vm);
    while (nox_next(vm, 2)) {
        if (!nox_is_number(vm, -1)) return nox_error_kind(vm, "argument", "rng->weighted: a weight is not a number");
        double weight = nox_to_number(vm, -1);
        if (weight > 0) {
            total += weight;
            positive++;
        }
        nox_pop(vm, 1);
    }
    if (positive == 0) {
        nox_push_nil(vm);
        return 1;
    }
    double roll = rng->unit() * total;
    nox_push_nil(vm);
    while (nox_next(vm, 2)) {
        double weight = nox_to_number(vm, -1);
        nox_pop(vm, 1);
        if (weight <= 0) continue;
        roll -= weight;
        // (The last one with a weight, whatever the rounding left over.)
        if (roll < 0 || --positive == 0) return 1;
    }
    return 0;
}

// rng->shuffle(list): shuffles the list in place and gives it back.
int rngShuffle(NoxVM *vm, int) {
    Rng *rng = rngArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    if (!nox_is_list(vm, 2)) return nox_error_kind(vm, "argument", "rng->shuffle takes a list");
    for (int i = nox_len(vm, 2) - 1; i > 0; i--) {
        int j = static_cast<int>(rng->between(0, i));
        if (i == j) continue;
        nox_push_number(vm, i);
        nox_get_index(vm, 2);  // list[i]
        nox_push_number(vm, j);
        nox_get_index(vm, 2);  // list[j]
        nox_push_number(vm, i);
        nox_push_value(vm, -2);
        nox_set_index(vm, 2);  // list[i] = old list[j]
        nox_pop(vm, 1);
        nox_push_number(vm, j);
        nox_push_value(vm, -2);
        nox_set_index(vm, 2);  // list[j] = old list[i]
        nox_pop(vm, 1);
    }
    nox_push_value(vm, 2);
    return 1;
}

int rngSave(NoxVM *vm, int) {
    Rng *rng = rngArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    std::string text = rng->save();
    nox_push_lstring(vm, text.data(), text.size());
    return 1;
}

// rng.clone(rng) and rng.load(state), for clone and serial (rng.save is
// the method above already).
int rngClone(NoxVM *vm, int) {
    Rng *rng = rngArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    push(vm, *rng);
    return 1;
}

int rngLoad(NoxVM *vm, int) {
    std::string_view state = textArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    if (!push(vm, Rng())->restore(state)) {
        return nox_error_kind(vm, "argument", "not a state that rng->save gave");
    }
    return 1;
}

int rngRestore(NoxVM *vm, int) {
    Rng *rng = rngArg(vm, 1);
    std::string_view state = textArg(vm, 2);
    if (nox_has_error(vm)) return 0;
    if (!rng->restore(state)) {
        return nox_error_kind(vm, "argument", "not a state that rng->save gave");
    }
    return 0;
}

}  // namespace

// rl.rng(seed): a number or a string; left out, a seed nobody can guess
// (Script::entropy: the same again when a recorded run is played again).
int newRng(NoxVM *vm, int argc) {
    std::uint64_t seed = 0;
    if (argc < 1 || nox_is_nil(vm, 1)) {
        seed = Script::of(vm).entropy();
    } else if (nox_is_string(vm, 1)) {
        seed = 14695981039346656037ULL;  // FNV-1a.
        for (char c : textAt(vm, 1)) seed = (seed ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
    } else {
        double value = nox_check_number(vm, 1);
        if (nox_has_error(vm)) return 0;
        if (value != std::floor(value) || std::abs(value) > 9007199254740992.0) {
            return nox_error_kind(vm, "argument", "a seed is a whole number or a string");
        }
        seed = static_cast<std::uint64_t>(static_cast<std::int64_t>(value));
    }
    push(vm, Rng(seed));
    return 1;
}

void setRngMethods(NoxVM *vm) {
    static constexpr Method rngMethods[] = {
        {"int", rngInt, 3, 3},
        {"float", rngFloat, 1, 1},
        {"chance", rngChance, 2, 2},
        {"pick", rngPick, 2, 2},
        {"weighted", rngWeighted, 2, 2},
        {"shuffle", rngShuffle, 2, 2},
        {"save", rngSave, 1, 1},
        {"restore", rngRestore, 2, 2},
        {"clone", rngClone, 1, 1},
        {"load", rngLoad, 1, 1},
    };
    setMethods(vm, kRngTag, rngMethods);
}

Rng *push(NoxVM *vm, Rng rng) { return pushOwned(vm, kRngTag, rng); }

Rng *rngArg(NoxVM *vm, int arg) { return owned<Rng>(nox_check_userdata(vm, arg, kRngTag)); }

}  // namespace lucerna
