#include "args.hpp"

namespace lucerna {

bool given(NoxVM *vm, int arg) { return nox_type(vm, arg) > NOX_TYPE_NIL; }

std::string_view textAt(NoxVM *vm, int index) {
    if (!nox_is_string(vm, index)) return {};
    size_t length = 0;
    const char *text = nox_to_string(vm, index, &length);
    return {text, length};
}

std::string_view textArg(NoxVM *vm, int arg) {
    size_t length = 0;
    const char *text = nox_check_string(vm, arg, &length);
    return text != nullptr ? std::string_view(text, length) : std::string_view();
}

std::optional<Color> colorAt(NoxVM *vm, int index) {
    if (nox_is_string(vm, index)) return Color::parse(textAt(vm, index));
    if (!nox_is_number(vm, index)) return std::nullopt;
    double value = nox_to_number(vm, index);
    if (value < 0 || value > 0xffffff || value != std::floor(value)) return std::nullopt;
    return Color::fromHex(static_cast<std::uint32_t>(value));
}

std::optional<Color> colorArg(NoxVM *vm, int arg) {
    if (!given(vm, arg)) return std::nullopt;
    std::optional<Color> color = colorAt(vm, arg);
    if (!color) {
        nox_error_kind(vm, "argument", "argument %d is not a colour: give \"#rrggbb\", \"#rgb\" or a number 0xrrggbb",
                       arg);
    }
    return color;
}

std::optional<std::string> textOption(NoxVM *vm, int index, const char *name) {
    std::optional<std::string> value;
    NoxType type = nox_get_field(vm, index, name);
    if (type == NOX_TYPE_STRING) {
        value.emplace(textAt(vm, -1));
    } else if (type != NOX_TYPE_NIL) {
        nox_error_kind(vm, "argument", "%s must be a string", name);
    }
    nox_pop(vm, 1);
    return value;
}

}  // namespace lucerna
