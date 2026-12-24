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
int fov(NoxVM *vm, int argc) {
    Field *opaque = fieldArg(vm, 1);
    int x = nox_check_integer(vm, 2);
    int y = nox_check_integer(vm, 3);
    int radius = nox_check_integer(vm, 4);
    Field *brightness = argc >= 5 && !nox_is_nil(vm, 5) ? fieldArg(vm, 5) : nullptr;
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

// rl.light(opaque, lights, ambient?): lights is a list of [x, y, radius,
// colour]. Gives a map of fields: red, green, blue and brightness.
int light(NoxVM *vm, int argc) {
    Field *opaque = fieldArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    if (!nox_is_list(vm, 2)) return nox_error_kind(vm, "argument", "rl.light takes a list of lights");
    Color ambient = kBlack;
    if (argc >= 3 && !nox_is_nil(vm, 3)) {
        std::optional<Color> color = colorAt(vm, 3);
        if (!color) return nox_error_kind(vm, "argument", "the ambient light is not a colour");
        ambient = *color;
    }
    std::vector<Light> lights;
    bool fine = readList(vm, 2, [&](int i, int at) {
        Light light;
        bool ok = nox_is_list(vm, at) && nox_len(vm, at) == 4 && intItem(vm, at, 0, light.at.x) &&
                  intItem(vm, at, 1, light.at.y);
        if (ok) {
            nox_push_number(vm, 2);
            nox_get_index(vm, at);
            ok = nox_is_number(vm, -1);
            light.radius = nox_to_number(vm, -1);
            nox_push_number(vm, 3);
            nox_get_index(vm, at);
            std::optional<Color> color = colorAt(vm, -1);
            ok = ok && color;
            light.color = color.value_or(kBlack);
        }
        if (!ok) nox_error_kind(vm, "argument", "light %d is not [x, y, radius, colour]", i);
        lights.push_back(light);
        return ok;
    });
    if (!fine) return 0;
    Lighting lit = lighting(*opaque, lights, ambient);
    nox_new_map(vm);
    std::pair<const char *, Field *> fields[] = {
        {"red", &lit.red}, {"green", &lit.green}, {"blue", &lit.blue}, {"brightness", &lit.brightness}};
    for (auto [name, field] : fields) {
        push(vm, std::move(*field));
        nox_set_field(vm, -2, name);
    }
    return 1;
}

}  // namespace lucerna
