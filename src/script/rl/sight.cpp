#include "../../core/sight.hpp"

#include <optional>
#include <vector>

#include "../args.hpp"
#include "parts.hpp"

namespace lucerna {

// rl.fov(opaque, x, y, radius, brightness?, least?, darkvision?): with a
// field of brightness, a cell beyond darkvision (0 if left out) is seen
// only if its brightness is at least least (0.5 if left out).
int fov(NoxVM *vm, int) {
    Field *opaque = fieldArg(vm, 1);
    const Point from = cellArg(vm, 2);
    int radius = nox_check_integer(vm, 4);
    Field *brightness = given(vm, 5) ? fieldArg(vm, 5) : nullptr;
    double least = nox_opt_number(vm, 6, 0.5);
    double darkvision = nox_opt_number(vm, 7, 0);
    if (nox_has_error(vm)) return 0;
    if (brightness != nullptr) {
        push(vm, fieldOfView(*opaque, from, radius, *brightness, least, darkvision));
    } else {
        push(vm, fieldOfView(*opaque, from, radius));
    }
    return 1;
}

std::optional<std::vector<Light>> lightsArg(NoxVM *vm, int arg) {
    std::vector<Light> lights;
    const bool fine = listArg(vm, arg, "[x, y, radius, colour]", [&](int at) {
        Light &light = lights.emplace_back();
        return itemsAt(vm, at, 4, light.at.x, light.at.y, light.radius, light.color);
    });
    return fine ? std::optional(std::move(lights)) : std::nullopt;
}

int pushLight(NoxVM *vm, Lighting lit) {
    nox_new_map(vm);
    setField(vm, "red", std::move(lit.red));
    setField(vm, "green", std::move(lit.green));
    setField(vm, "blue", std::move(lit.blue));
    setField(vm, "brightness", std::move(lit.brightness));
    return 1;
}

// rl.light(opaque, lights, ambient?): lights is a list of [x, y, radius,
// colour], and what they are added to a colour or the light of others.
// Gives a map of fields: red, green, blue and brightness.
int light(NoxVM *vm, int) {
    Field *opaque = fieldArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    const std::optional<std::vector<Light>> lights = lightsArg(vm, 2);
    if (!lights) return 0;
    if (!nox_is_map(vm, 3)) {
        Color ambient = colorArg(vm, 3).value_or(kBlack);
        return nox_has_error(vm) ? 0 : pushLight(vm, lighting(*opaque, *lights, ambient));
    }
    const std::optional<LitFields> ambient = lightArg(vm, 3);
    if (!ambient) return 0;
    const auto &[red, green, blue] = *ambient;
    if (!red->fits(*opaque)) return nox_error_argument(vm, 3, "the light of a map of another size");
    return pushLight(vm, lighting(*opaque, *lights, Lighting{*red, *green, *blue}));
}

std::optional<LitFields> lightArg(NoxVM *vm, int arg) {
    if (nox_is_map(vm, arg)) {
        auto part = [&](const char *name) {
            nox_get_field(vm, arg, name);
            const Field *field = toField(vm, -1);
            nox_pop(vm, 1);
            return field;
        };
        const Field *red = part("red");
        const Field *green = part("green");
        const Field *blue = part("blue");
        if (red != nullptr && green != nullptr && blue != nullptr && red->fits(*green) && red->fits(*blue)) return LitFields{red, green, blue};
    }
    nox_error_argument(vm, arg, "not a light that rl.light gave");
    return std::nullopt;
}

}  // namespace lucerna
