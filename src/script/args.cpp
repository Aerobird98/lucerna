#include "args.hpp"

#include "../core/utf8.hpp"

namespace lucerna {

bool given(NoxVM *vm, int arg) { return nox_type(vm, arg) > NOX_TYPE_NIL; }

bool typeArg(NoxVM *vm, int arg, NoxType type) {
    const NoxType is = nox_type(vm, arg);
    if (is != type) nox_error_argument(vm, arg, "%s expected, got %s", nox_type_name(type), nox_type_name(is));
    return is == type;
}

std::string_view textAt(NoxVM *vm, int index) {
    size_t length = 0;
    const char *text = nox_to_string(vm, index, &length);
    return text != nullptr ? std::string_view(text, length) : std::string_view();
}

std::string_view textArg(NoxVM *vm, int arg) {
    nox_check_string(vm, arg, nullptr);
    return textAt(vm, arg);
}

Point cellArg(NoxVM *vm, int arg) { return {nox_check_integer(vm, arg), nox_check_integer(vm, arg + 1)}; }

std::optional<Color> colorAt(NoxVM *vm, int index) {
    if (nox_is_string(vm, index)) return Color::parse(textAt(vm, index));
    const std::optional<int> value = valueAt<int>(vm, index);
    if (!value || *value < 0 || *value > 0xffffff) return std::nullopt;
    return Color::fromHex(static_cast<std::uint32_t>(*value));
}

std::optional<Color> colorArg(NoxVM *vm, int arg) {
    if (!given(vm, arg)) return std::nullopt;
    const std::optional<Color> color = colorAt(vm, arg);
    if (!color) nox_error_argument(vm, arg, "not a colour: \"#rrggbb\", \"#rgb\" or a number 0xrrggbb");
    return color;
}

std::optional<char32_t> glyphAt(NoxVM *vm, int index) {
    if (nox_is_string(vm, index)) {
        const std::u32string glyphs = decodeUtf8(textAt(vm, index));
        return glyphs.size() == 1 ? std::optional(glyphs[0]) : std::nullopt;
    }
    const std::optional<int> value = valueAt<int>(vm, index);
    if (!value || *value < 0 || *value > 0x10ffff) return std::nullopt;
    return static_cast<char32_t>(*value);
}

char32_t glyphArg(NoxVM *vm, int arg) {
    const std::optional<char32_t> glyph = glyphAt(vm, arg);
    if (!glyph) nox_error_argument(vm, arg, "not one character");
    return glyph.value_or(U' ');
}

void pushItem(NoxVM *vm, int index, int i) {
    nox_push_number(vm, i);
    nox_get_index(vm, index);
}

void OptionMap::flag(const char *name, bool &option) const {
    read(name, "true or false", [&](int at) {
        option = nox_to_bool(vm_, at);
        return nox_is_bool(vm_, at);
    });
}

void OptionMap::text(const char *name, std::string &option) const {
    read(name, "a string", [&](int at) {
        option = textAt(vm_, at);
        return nox_is_string(vm_, at);
    });
}

}  // namespace lucerna
