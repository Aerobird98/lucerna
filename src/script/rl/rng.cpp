#include <cmath>
#include <cstdint>
#include <string>

#include "../../core/hash.hpp"
#include "../args.hpp"
#include "../script.hpp"
#include "parts.hpp"

namespace lucerna {

namespace {

constexpr const char *kRngTag = "rl.rng";

// Argument [arg], which must be a whole number, and none that a script cannot
// tell from the next.
std::int64_t wholeArg(NoxVM *vm, int arg) {
    const double value = nox_check_number(vm, arg);
    if (value == std::floor(value) && std::abs(value) <= 9007199254740992.0) return static_cast<std::int64_t>(value);
    return nox_error_argument(vm, arg, "integer expected");
}

// Puts a generator where argument [arg], what rng->save gave, says it was.
void restore(NoxVM *vm, Rng *rng, int arg) {
    const std::string_view state = textArg(vm, arg);
    if (nox_has_error(vm)) return;
    if (!rng->restore(state)) nox_error_argument(vm, arg, "not a state that rng->save gave");
}

// rng->int(low, high): both included.
int rngInt(NoxVM *vm, int) {
    Rng *rng = rngArg(vm, 1);
    const std::int64_t low = wholeArg(vm, 2);
    const std::int64_t high = wholeArg(vm, 3);
    if (high < low) nox_error_argument(vm, 3, "%lld is less than %lld", static_cast<long long>(high), static_cast<long long>(low));
    if (nox_has_error(vm)) return 0;
    pushValue(vm, rng->between(low, high));
    return 1;
}

int rngFloat(NoxVM *vm, int) {
    Rng *rng = rngArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    pushValue(vm, rng->unit());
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
    if (!nox_check_type(vm, 2, NOX_TYPE_LIST) || nox_has_error(vm)) return 0;
    const int length = nox_len(vm, 2);
    if (length == 0) return 0;
    pushItem(vm, 2, rng->below(length));
    return 1;
}

// rng->weighted(weights): a key of a list or a map of weights, picked in
// proportion to its weight (an index of a list); nil if no weight is above
// 0. One roll, so any table of frequencies is picked from the same way.
int rngWeighted(NoxVM *vm, int) {
    Rng *rng = rngArg(vm, 1);
    if (!nox_is_list(vm, 2) && !nox_is_map(vm, 2)) nox_error_argument(vm, 2, "list or map expected, got %s", nox_type_name(nox_type(vm, 2)));
    if (nox_has_error(vm)) return 0;
    double total = 0;
    int positive = 0;
    nox_push_nil(vm);
    while (nox_next(vm, 2)) {
        if (!nox_is_number(vm, -1)) return nox_error_argument(vm, 2, "a weight is not a number");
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
    if (!nox_check_type(vm, 2, NOX_TYPE_LIST) || nox_has_error(vm)) return 0;
    for (int i = nox_len(vm, 2) - 1; i > 0; i--) {
        // Each is put where the other was, taken from the top.
        const int j = rng->below(i + 1);
        nox_push_number(vm, j);
        pushItem(vm, 2, i);
        nox_push_number(vm, i);
        pushItem(vm, 2, j);
        nox_set_index(vm, 2);
        nox_set_index(vm, 2);
    }
    nox_push_value(vm, 2);
    return 1;
}

int rngSave(NoxVM *vm, int) {
    Rng *rng = rngArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    pushValue(vm, rng->save());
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
    restore(vm, push(vm, Rng()), 1);
    return 1;
}

int rngRestore(NoxVM *vm, int) {
    if (Rng *rng = rngArg(vm, 1)) restore(vm, rng, 2);
    return 0;
}

}  // namespace

// rl.rng(seed): a number or a string; left out, a seed nobody can guess
// (Script::entropy: the same again when a recorded run is played again).
int newRng(NoxVM *vm, int) {
    const std::uint64_t seed = given(vm, 1) ? seedArg(vm, 1) : Script::of(vm).entropy();
    if (nox_has_error(vm)) return 0;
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

std::uint64_t seedArg(NoxVM *vm, int arg) {
    if (!nox_is_string(vm, arg)) return static_cast<std::uint64_t>(wholeArg(vm, arg));
    std::uint64_t seed = kHashStart;
    for (char c : textAt(vm, arg)) seed = hashed(seed, static_cast<unsigned char>(c));
    return seed;
}

Rng *push(NoxVM *vm, Rng rng) { return pushOwned(vm, kRngTag, rng); }

Rng *rngArg(NoxVM *vm, int arg) { return owned<Rng>(nox_check_userdata(vm, arg, kRngTag)); }

}  // namespace lucerna
