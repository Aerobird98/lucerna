#include "../../core/sight.hpp"

#include <optional>
#include <utility>
#include <vector>

#include "../args.hpp"
#include "parts.hpp"

namespace lucerna {

// rl.fov(opaque, x, y, radius, brightness?, least?, darkvision?): with a
// field of brightness, a cell beyond darkvision (0 if left out) is seen
// only if its brightness is at least least (0.5 if left out).
int fov(NoxVM *vm, int) {
    Field *opaque = fieldArg(vm, 1);
    int x = nox_check_integer(vm, 2);
    int y = nox_check_integer(vm, 3);
    int radius = nox_check_integer(vm, 4);
    Field *brightness = given(vm, 5) ? fieldArg(vm, 5) : nullptr;
    double least = nox_opt_number(vm, 6, 0.5);
    double darkvision = nox_opt_number(vm, 7, 0);
    if (nox_has_error(vm)) return 0;
    if (brightness != nullptr) {
        push(vm, fieldOfView(*opaque, {x, y}, radius, *brightness, least, darkvision));
    } else {
        push(vm, fieldOfView(*opaque, {x, y}, radius));
    }
    return 1;
}

std::optional<std::vector<Light>> lightsArg(NoxVM *vm, int arg) {
    if (!nox_is_list(vm, arg)) {
        nox_error_kind(vm, "argument", "argument %d must be a list of lights", arg);
        return std::nullopt;
    }
    std::vector<Light> lights;
    bool fine = readList(vm, arg, [&](int i, int at) {
        Light light;
        bool ok = nox_is_list(vm, at) && nox_len(vm, at) == 4 && numberItem(vm, at, 0, light.at.x) &&
                  numberItem(vm, at, 1, light.at.y) && numberItem(vm, at, 2, light.radius);
        if (ok) {
            nox_push_number(vm, 3);
            nox_get_index(vm, at);
            std::optional<Color> color = colorAt(vm, -1);
            ok = color.has_value();
            light.color = color.value_or(kBlack);
        }
        if (!ok) nox_error_kind(vm, "argument", "light %d is not [x, y, radius, colour]", i);
        lights.push_back(light);
        return ok;
    });
    return fine ? std::optional(std::move(lights)) : std::nullopt;
}

// rl.light(opaque, lights, ambient?): lights is a list of [x, y, radius,
// colour]. Gives a map of fields: red, green, blue and brightness.
int light(NoxVM *vm, int) {
    Field *opaque = fieldArg(vm, 1);
    Color ambient = colorArg(vm, 3).value_or(kBlack);
    if (nox_has_error(vm)) return 0;
    const std::optional<std::vector<Light>> lights = lightsArg(vm, 2);
    if (!lights) return 0;
    Lighting lit = lighting(*opaque, *lights, ambient);
    nox_new_map(vm);
    std::pair<const char *, Field *> fields[] = {
        {"red", &lit.red}, {"green", &lit.green}, {"blue", &lit.blue}, {"brightness", &lit.brightness}};
    for (auto [name, field] : fields) {
        push(vm, std::move(*field));
        nox_set_field(vm, -2, name);
    }
    return 1;
}

std::optional<LitFields> lightArg(NoxVM *vm, int arg) {
    LitFields light{};
    bool fine = nox_is_map(vm, arg);
    for (std::size_t i = 0; fine && i < light.size(); i++) {
        static constexpr const char *kNames[] = {"red", "green", "blue"};
        nox_get_field(vm, arg, kNames[i]);
        light[i] = toField(vm, -1);
        nox_pop(vm, 1);
        fine = light[i] != nullptr && light[i]->width() == light[0]->width() && light[i]->height() == light[0]->height();
    }
    if (fine) return light;
    nox_error_kind(vm, "argument", "argument %d is not a light that rl.light gave", arg);
    return std::nullopt;
}

}  // namespace lucerna
