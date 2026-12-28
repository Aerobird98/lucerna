// What a script gives the functions of the engine's modules, read from the
// stack of Nox, and what they give it. Whatever is not as it should be raises
// the script's error, which nox_has_error tells of; the first one stands.
#pragma once

#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>

#include "../core/cells.hpp"
#include "../core/color.hpp"
#include "nox.h"

namespace lucerna {

// Whether argument [arg] is given: there, and not nil. (To be asked before
// anything is pushed onto the stack.)
bool given(NoxVM *vm, int arg);
// Whether argument [arg] is of a type, which it must be.
bool typeArg(NoxVM *vm, int arg, NoxType type);

// The text at [index], which stays while it is on the stack; empty for
// what is no text.
std::string_view textAt(NoxVM *vm, int index);
// Argument [arg], which must be a text.
std::string_view textArg(NoxVM *vm, int arg);

// Arguments [arg] and the next, which must be whole numbers: a cell.
Point cellArg(NoxVM *vm, int arg);

// The colour at [index]: "#rrggbb", "#rgb" or a number 0xRRGGBB. Nothing,
// and no error, for anything else.
std::optional<Color> colorAt(NoxVM *vm, int index);
// Argument [arg], which must be a colour if it is given: nothing if it is
// not.
std::optional<Color> colorArg(NoxVM *vm, int arg);

// The glyph at [index]: a text of one character, or its code point. Nothing,
// and no error, for anything else.
std::optional<char32_t> glyphAt(NoxVM *vm, int index);
// Argument [arg], which must be a glyph.
char32_t glyphArg(NoxVM *vm, int arg);

// The value at [index] as one of C++: a colour, a glyph, or a number, a whole
// one if [Value] is. Nothing, and no error, for anything else.
template <typename Value>
std::optional<Value> valueAt(NoxVM *vm, int index) {
    if constexpr (std::is_same_v<Value, Color>) {
        return colorAt(vm, index);
    } else if constexpr (std::is_same_v<Value, char32_t>) {
        return glyphAt(vm, index);
    } else {
        if (!nox_is_number(vm, index)) return std::nullopt;
        const double value = nox_to_number(vm, index);
        if (std::is_integral_v<Value> && (value != std::floor(value) || std::abs(value) >= 1e9)) return std::nullopt;
        return static_cast<Value>(value);
    }
}

// Leaves item [i] of the list at [index] (not a negative one) on the stack.
void pushItem(NoxVM *vm, int index, int i);

// That item, as valueAt reads it.
template <typename Value>
std::optional<Value> itemAt(NoxVM *vm, int index, int i) {
    pushItem(vm, index, i);
    const std::optional<Value> value = valueAt<Value>(vm, -1);
    nox_pop(vm, 1);
    return value;
}

// Reads the list at [index] (not a negative one) into [values], an item into
// each, as valueAt reads it. So many at the least must be there; a later one
// that is not, or is nil, leaves its value as it is. False for anything else.
template <typename... Value>
bool itemsAt(NoxVM *vm, int index, int least, Value &...values) {
    const int count = nox_is_list(vm, index) ? nox_len(vm, index) : -1;
    int next = 0;
    auto read = [&](auto &value) {
        const int i = next++;
        if (i >= count) return true;
        pushItem(vm, index, i);
        const auto item = valueAt<std::remove_reference_t<decltype(value)>>(vm, -1);
        const bool left = i >= least && nox_is_nil(vm, -1);
        nox_pop(vm, 1);
        if (item) value = *item;
        return item || left;
    };
    return count >= least && count <= static_cast<int>(sizeof...(values)) && (read(values) && ...);
}

// Reads the list at [index] (not a negative one): read(i, at) for each
// item, which is at [at] of the stack, and gone after with whatever was
// left above it. False, and no more are read, once [read] says so.
template <typename Read>
bool readList(NoxVM *vm, int index, Read read) {
    const int count = nox_len(vm, index);
    for (int i = 0; i < count; i++) {
        pushItem(vm, index, i);
        const int at = nox_get_top(vm);
        const bool fine = read(i, at);
        nox_set_top(vm, at - 1);
        if (!fine) return false;
    }
    return true;
}
// Argument [arg], which must be a list: read(at) for each item, which must be
// what [wants] says, if it says no. False with the error raised.
template <typename Read>
bool listArg(NoxVM *vm, int arg, const char *wants, Read read) {
    return typeArg(vm, arg, NOX_TYPE_LIST) && readList(vm, arg, [&](int i, int at) {
               const bool fine = read(at);
               if (!fine) nox_error_argument(vm, arg, "item %d is not %s", i, wants);
               return fine;
           });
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
        if (!fine) nox_error_argument(vm, arg, "a map from numbers to %s expected", wants);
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

// The options a script gives in a map, argument [arg] or a part of it. One that
// is left out stays as it is, and what each must be is told by its name.
class OptionMap {
   public:
    // All of argument [arg], which must be a map.
    OptionMap(NoxVM *vm, int arg) : OptionMap(vm, arg, arg, "") { typeArg(vm, arg, NOX_TYPE_MAP); }

    // One of any kind, if it is there: read(at) says whether what is at [at] of
    // the stack is what [wants] says.
    template <typename Read>
    void read(const char *name, const char *wants, Read read) const {
        if (nox_get_field(vm_, index_, name) != NOX_TYPE_NIL && !read(nox_get_top(vm_))) {
            nox_error_argument(vm_, arg_, "%s%s must be %s", path_.c_str(), name, wants);
        }
        nox_pop(vm_, 1);
    }
    // A number, a whole one if [option] is.
    template <typename Number>
    void number(const char *name, Number &option, double min, double max) const {
        if (nox_get_field(vm_, index_, name) != NOX_TYPE_NIL) {
            const std::optional<Number> value = valueAt<Number>(vm_, -1);
            if (value && *value >= min && *value <= max) {
                option = *value;
            } else {
                nox_error_argument(vm_, arg_, "%s%s must be a %snumber from %g to %g", path_.c_str(), name,
                                   std::is_integral_v<Number> ? "whole " : "", min, max);
            }
        }
        nox_pop(vm_, 1);
    }
    void flag(const char *name, bool &option) const;
    void text(const char *name, std::string &option) const;
    // A map of options of its own, read(options), or a list of such maps,
    // read(i, options) for each.
    template <typename Read>
    void map(const char *name, Read options) const {
        read(name, "a map", [&](int at) {
            if (!nox_is_map(vm_, at)) return false;
            options(OptionMap(vm_, arg_, at, path_ + name + "."));
            return true;
        });
    }
    template <typename Read>
    void maps(const char *name, Read options) const {
        read(name, "a list of maps", [&](int at) {
            return nox_is_list(vm_, at) && readList(vm_, at, [&](int i, int item) {
                       if (!nox_is_map(vm_, item)) return false;
                       options(i, OptionMap(vm_, arg_, item, path_ + name + "[" + std::to_string(i) + "]."));
                       return true;
                   });
        });
    }

   private:
    // The map at [index] (not a negative one), whose options begin with [path] in
    // an error.
    OptionMap(NoxVM *vm, int arg, int index, std::string path) : vm_(vm), arg_(arg), index_(index), path_(std::move(path)) {}

    NoxVM *vm_;
    int arg_;
    int index_;
    std::string path_;
};

// Leaves a number, a truth, a text or nothing (nil) on the stack.
template <typename Value>
void pushValue(NoxVM *vm, const Value &value) {
    if constexpr (std::is_same_v<Value, std::monostate>) {
        nox_push_nil(vm);
    } else if constexpr (std::is_same_v<Value, bool>) {
        nox_push_bool(vm, value);
    } else if constexpr (std::is_arithmetic_v<Value>) {
        nox_push_number(vm, static_cast<double>(value));
    } else {
        const std::string_view text = value;
        nox_push_lstring(vm, text.data(), text.size());
    }
}
// Sets the field [name] of the map at the top to one, or adds one to the end of
// the list there: false with the error raised if there is no room for it.
template <typename Value>
void setField(NoxVM *vm, const char *name, const Value &value) {
    pushValue(vm, value);
    nox_set_field(vm, -2, name);
}
template <typename Value>
bool addItem(NoxVM *vm, const Value &value) {
    pushValue(vm, value);
    return nox_append(vm, -2);
}

}  // namespace lucerna
