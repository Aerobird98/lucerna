#include "args.hpp"

namespace lucerna {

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

bool intItem(NoxVM *vm, int index, int i, int &out) {
    nox_push_number(vm, i);
    nox_get_index(vm, index);
    double value = nox_to_number(vm, -1);
    bool ok = nox_is_number(vm, -1) && value == std::floor(value) && std::abs(value) < 1e9;
    nox_pop(vm, 1);
    if (ok) out = static_cast<int>(value);
    return ok;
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
