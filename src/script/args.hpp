// What a script gives the functions of the engine's modules, read from the
// stack of Nox. Whatever is not as it should be raises the script's error,
// which nox_has_error tells of.
#pragma once

#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>

#include "../core/color.hpp"
#include "nox.h"

namespace lucerna {

// Whether argument [arg] is given: there, and not nil. (To be asked before
// anything is pushed onto the stack.)
bool given(NoxVM *vm, int arg);

// The text at [index], which stays while it is on the stack; empty for
// what is no text.
std::string_view textAt(NoxVM *vm, int index);
// Argument [arg], which must be a text.
std::string_view textArg(NoxVM *vm, int arg);

// The colour at [index]: "#rrggbb", "#rgb" or a number 0xRRGGBB. Nothing,
// and no error, for anything else.
std::optional<Color> colorAt(NoxVM *vm, int index);
// Argument [arg], which must be a colour if it is given: nothing if it is
// not.
std::optional<Color> colorArg(NoxVM *vm, int arg);

// Item [i] of the list at [index] (not a negative one) as a number, a whole
// one if [out] is; false, and [out] left as it is, for anything else.
template <typename Number>
bool numberItem(NoxVM *vm, int index, int i, Number &out) {
    nox_push_number(vm, i);
    nox_get_index(vm, index);
    double value = nox_to_number(vm, -1);
    bool ok = nox_is_number(vm, -1);
    if constexpr (std::is_integral_v<Number>) ok = ok && value == std::floor(value) && std::abs(value) < 1e9;
    nox_pop(vm, 1);
    if (ok) out = static_cast<Number>(value);
    return ok;
}

// Reads the list at [index] (not a negative one): read(i, at) for each
// item, which is at [at] of the stack, and gone after with whatever was
// left above it. False, and no more are read, once [read] says so.
template <typename Read>
bool readList(NoxVM *vm, int index, Read read) {
    int count = nox_len(vm, index);
    for (int i = 0; i < count; i++) {
        nox_push_number(vm, i);
        nox_get_index(vm, index);
        int at = nox_get_top(vm);
        bool fine = read(i, at);
        nox_set_top(vm, at - 1);
        if (!fine) return false;
    }
    return true;
}

// What a map of a script has for numbers.
template <typename Value>
class ByNumber {
   public:
    // Reads argument [arg]: read(index) gives the value at an index of the
    // stack, or nothing for what is none. [wants] is for the error.
    template <typename Read>
    ByNumber(NoxVM *vm, int arg, const char *wants, Read read) {
        bool fine = nox_is_map(vm, arg);
        if (fine) nox_push_nil(vm);
        while (fine && nox_next(vm, arg)) {
            std::optional<Value> value = read(nox_get_top(vm));
            fine = value && nox_is_number(vm, -2);
            if (fine) values_.emplace(nox_to_number(vm, -2), *value);
            nox_pop(vm, 1);
        }
        if (!fine) nox_error_kind(vm, "argument", "argument %d must be a map: %s", arg, wants);
    }

    // Null if it has none.
    const Value *find(double number) {
        // (Cells side by side mostly hold the same: it is looked up once.)
        if (number != last_) {
            auto found = values_.find(number);
            found_ = found == values_.end() ? nullptr : &found->second;
            last_ = number;
        }
        return found_;
    }

   private:
    std::unordered_map<double, Value> values_;
    double last_ = std::numeric_limits<double>::quiet_NaN();
    const Value *found_ = nullptr;
};

// Reads the number option [name] of the map at [index] into [option], a
// whole one if that is; it keeps its default when there is none.
template <typename Number>
void numberOption(NoxVM *vm, int index, const char *name, Number &option, double min, double max) {
    constexpr bool kWhole = std::is_integral_v<Number>;
    NoxType type = nox_get_field(vm, index, name);
    if (type == NOX_TYPE_NUMBER) {
        double value = nox_to_number(vm, -1);
        if (value >= min && value <= max && (!kWhole || value == std::floor(value))) {
            option = static_cast<Number>(value);
        } else {
            nox_error_kind(vm, "argument", "%s must be %s from %g to %g", name, kWhole ? "a whole number" : "a number", min, max);
        }
    } else if (type != NOX_TYPE_NIL) {
        nox_error_kind(vm, "argument", "%s must be a number", name);
    }
    nox_pop(vm, 1);
}

// The text option [name] of the map at [index], if it is there.
std::optional<std::string> textOption(NoxVM *vm, int index, const char *name);

// The option [name] of the map at [index], a list, each item read as
// readList does; none is no items. False with the error raised.
template <typename Read>
bool listOption(NoxVM *vm, int index, const char *name, Read read) {
    NoxType type = nox_get_field(vm, index, name);
    bool fine = type == NOX_TYPE_NIL;
    if (type == NOX_TYPE_LIST) {
        fine = readList(vm, nox_get_top(vm), read);
    } else if (!fine) {
        nox_error_kind(vm, "argument", "%s must be a list", name);
    }
    nox_pop(vm, 1);
    return fine;
}

}  // namespace lucerna
