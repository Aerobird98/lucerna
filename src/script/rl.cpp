#include "rl.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <random>
#include <string>
#include <utility>

#include "../core/rl.hpp"
#include "nox.h"
#include "script.hpp"

namespace lucerna {

namespace {

constexpr const char *kFieldTag = "rl.field";
constexpr const char *kRngTag = "rl.rng";
constexpr int kMaxCells = 1 << 24;

// Userdata hold a pointer to the C++ object, deleted by the finalizer.
template <typename T>
void finalize(void *data) {
    delete *static_cast<T **>(data);
}

template <typename T>
T *push(NoxVM *vm, T *object, const char *tag) {
    *static_cast<T **>(nox_new_userdata(vm, sizeof(T *), tag, finalize<T>)) = object;
    return object;
}

Field *fieldArg(NoxVM *vm, int arg) {
    void *data = nox_check_userdata(vm, arg, kFieldTag);
    return data != nullptr ? *static_cast<Field **>(data) : nullptr;
}

Rng *rngArg(NoxVM *vm, int arg) {
    void *data = nox_check_userdata(vm, arg, kRngTag);
    return data != nullptr ? *static_cast<Rng **>(data) : nullptr;
}

void pushPoint(NoxVM *vm, Point p) {
    nox_new_list(vm);
    nox_push_number(vm, p.x);
    nox_append(vm, -2);
    nox_push_number(vm, p.y);
    nox_append(vm, -2);
}

// Item [i] of the list at [index] (not a negative one) as a whole number,
// or false.
bool intItem(NoxVM *vm, int index, int i, int &out) {
    nox_push_number(vm, i);
    nox_get_index(vm, index);
    double value = nox_to_number(vm, -1);
    bool ok = nox_is_number(vm, -1) && value == std::floor(value) && std::abs(value) < 1e9;
    nox_pop(vm, 1);
    if (ok) out = static_cast<int>(value);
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

// rl.field(width, height, value = 0)
int newField(NoxVM *vm, int) {
    int width = nox_check_integer(vm, 1);
    int height = nox_check_integer(vm, 2);
    double value = nox_opt_number(vm, 3, 0);
    if (nox_has_error(vm)) return 0;
    if (width < 1 || height < 1 || static_cast<long long>(width) * height > kMaxCells) {
        return nox_error_kind(vm, "argument", "a field is 1 to %d cells, not %d by %d", kMaxCells, width, height);
    }
    push(vm, new Field(width, height, value), kFieldTag);
    return 1;
}

// field->get(x, y): nil outside the field.
int fieldGet(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    int x = nox_check_integer(vm, 2);
    int y = nox_check_integer(vm, 3);
    if (nox_has_error(vm)) return 0;
    if (!field->inside(x, y)) return 0;
    nox_push_number(vm, field->at(x, y));
    return 1;
}

// field->set(x, y, value): nothing outside the field.
int fieldSet(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    int x = nox_check_integer(vm, 2);
    int y = nox_check_integer(vm, 3);
    double value = nox_check_number(vm, 4);
    if (nox_has_error(vm)) return 0;
    if (field->inside(x, y)) field->at(x, y) = value;
    return 0;
}

int fieldFill(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    double value = nox_check_number(vm, 2);
    if (nox_has_error(vm)) return 0;
    field->fill(value);
    return 0;
}

int fieldCopy(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    push(vm, new Field(*field), kFieldTag);
    return 1;
}

// field->cells(value): the cells that hold the value, a list of [x, y],
// row by row.
int fieldCells(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    double value = nox_check_number(vm, 2);
    if (nox_has_error(vm)) return 0;
    nox_new_list(vm);
    for (int y = 0; y < field->height(); y++) {
        for (int x = 0; x < field->width(); x++) {
            if (field->at(x, y) != value) continue;
            pushPoint(vm, {x, y});
            if (!nox_append(vm, -2)) return nox_error_kind(vm, "memory", "out of memory");
        }
    }
    return 1;
}

// What clone and serial (Nox's snapshots) use: field.clone(field) is
// field->copy(); field.save(field) is plain data, [width, height] and
// then runs of [value, count], with "inf", "-inf" and "nan" as strings
// (JSON has no such numbers); field.load(data) makes the field again.
void pushCellValue(NoxVM *vm, double value) {
    if (std::isfinite(value)) {
        nox_push_number(vm, value);
    } else {
        nox_push_string(vm, std::isnan(value) ? "nan" : value > 0 ? "inf"
                                                                  : "-inf");
    }
}

int fieldSave(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    nox_new_list(vm);
    nox_push_number(vm, field->width());
    nox_append(vm, -2);
    nox_push_number(vm, field->height());
    nox_append(vm, -2);
    int width = field->width();
    long long cells = static_cast<long long>(width) * field->height();
    for (long long i = 0; i < cells;) {
        double value = field->at(static_cast<int>(i % width), static_cast<int>(i / width));
        long long run = 1;
        auto same = [&](double other) { return other == value || (std::isnan(other) && std::isnan(value)); };
        while (i + run < cells && same(field->at(static_cast<int>((i + run) % width), static_cast<int>((i + run) / width)))) {
            run++;
        }
        pushCellValue(vm, value);
        if (!nox_append(vm, -2)) return nox_error_kind(vm, "memory", "out of memory");
        nox_push_number(vm, static_cast<double>(run));
        if (!nox_append(vm, -2)) return nox_error_kind(vm, "memory", "out of memory");
        i += run;
    }
    return 1;
}

int fieldLoad(NoxVM *vm, int) {
    int width = 0, height = 0;
    if (!nox_is_list(vm, 1) || !intItem(vm, 1, 0, width) || !intItem(vm, 1, 1, height) || width < 1 || height < 1 ||
        static_cast<long long>(width) * height > kMaxCells) {
        return nox_error_kind(vm, "argument", "not what field.save gave");
    }
    Field *field = new Field(width, height);
    push(vm, field, kFieldTag);
    long long cells = static_cast<long long>(width) * height, at = 0;
    int length = nox_len(vm, 1);
    for (int i = 2; i + 1 < length; i += 2) {
        nox_push_number(vm, i);
        nox_get_index(vm, 1);
        double value = 0;
        bool ok = true;
        if (nox_is_number(vm, -1)) {
            value = nox_to_number(vm, -1);
        } else {
            size_t size = 0;
            const char *text = nox_to_string(vm, -1, &size);
            std::string name = text != nullptr ? std::string(text, size) : "";
            if (name == "inf")
                value = INFINITY;
            else if (name == "-inf")
                value = -INFINITY;
            else if (name == "nan")
                value = NAN;
            else
                ok = false;
        }
        nox_pop(vm, 1);
        int run = 0;
        if (!ok || !intItem(vm, 1, i + 1, run) || run < 1 || at + run > cells) {
            return nox_error_kind(vm, "argument", "not what field.save gave");
        }
        for (int k = 0; k < run; k++, at++) {
            field->at(static_cast<int>(at % width), static_cast<int>(at / width)) = value;
        }
    }
    if (at != cells || length % 2 != 0) return nox_error_kind(vm, "argument", "not what field.save gave");
    return 1;
}

// field.width, field.height
int fieldAccess(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    size_t length = 0;
    const char *key = nox_to_string(vm, 2, &length);
    std::string name = key != nullptr ? std::string(key, length) : "";
    if (name == "width") {
        nox_push_number(vm, field->width());
    } else if (name == "height") {
        nox_push_number(vm, field->height());
    } else {
        return 0;
    }
    return 1;
}

// rl.rng(seed): a number or a string; left out, a seed nobody can guess
// (Script::entropy: the same again when a recorded run is played again).
int newRng(NoxVM *vm, int argc) {
    std::uint64_t seed = 0;
    if (argc < 1 || nox_is_nil(vm, 1)) {
        seed = Script::of(vm).entropy();
    } else if (nox_is_string(vm, 1)) {
        size_t length = 0;
        const char *text = nox_to_string(vm, 1, &length);
        seed = 14695981039346656037ULL;  // FNV-1a.
        for (size_t i = 0; i < length; i++) {
            seed = (seed ^ static_cast<unsigned char>(text[i])) * 1099511628211ULL;
        }
    } else {
        double value = nox_check_number(vm, 1);
        if (nox_has_error(vm)) return 0;
        if (value != std::floor(value) || std::abs(value) > 9007199254740992.0) {
            return nox_error_kind(vm, "argument", "a seed is a whole number or a string");
        }
        seed = static_cast<std::uint64_t>(static_cast<std::int64_t>(value));
    }
    push(vm, new Rng(seed), kRngTag);
    return 1;
}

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
    push(vm, new Rng(*rng), kRngTag);
    return 1;
}

int rngLoad(NoxVM *vm, int) {
    size_t length = 0;
    const char *text = nox_check_string(vm, 1, &length);
    if (nox_has_error(vm)) return 0;
    Rng *rng = new Rng();
    push(vm, rng, kRngTag);
    if (!rng->restore(std::string_view(text, length))) {
        return nox_error_kind(vm, "argument", "not a state that rng->save gave");
    }
    return 1;
}

int rngRestore(NoxVM *vm, int) {
    Rng *rng = rngArg(vm, 1);
    size_t length = 0;
    const char *text = nox_check_string(vm, 2, &length);
    if (nox_has_error(vm)) return 0;
    if (!rng->restore(std::string_view(text, length))) {
        return nox_error_kind(vm, "argument", "not a state that rng->save gave");
    }
    return 0;
}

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
        push(vm, new Field(fieldOfView(*opaque, {x, y}, radius, *brightness, least, darkvision)), kFieldTag);
    } else {
        push(vm, new Field(fieldOfView(*opaque, {x, y}, radius)), kFieldTag);
    }
    return 1;
}

// A colour at [index]: "#rrggbb", "#rgb" or a number 0xrrggbb.
bool colorAt(NoxVM *vm, int index, Color &out) {
    if (nox_is_number(vm, index)) {
        double value = nox_to_number(vm, index);
        if (value < 0 || value > 0xffffff || value != std::floor(value)) return false;
        out = Color::fromHex(static_cast<std::uint32_t>(value));
        return true;
    }
    if (!nox_is_string(vm, index)) return false;
    size_t length = 0;
    const char *text = nox_to_string(vm, index, &length);
    std::optional<Color> color = Color::parse(std::string_view(text, length));
    if (color) out = *color;
    return color.has_value();
}

// rl.light(opaque, lights, ambient?): lights is a list of [x, y, radius,
// colour]. Gives a map of fields: red, green, blue and brightness.
int light(NoxVM *vm, int argc) {
    Field *opaque = fieldArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    if (!nox_is_list(vm, 2)) return nox_error_kind(vm, "argument", "rl.light takes a list of lights");
    Color ambient = kBlack;
    if (argc >= 3 && !nox_is_nil(vm, 3) && !colorAt(vm, 3, ambient)) {
        return nox_error_kind(vm, "argument", "the ambient light is not a colour");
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
            ok = ok && colorAt(vm, -1, light.color);
        }
        if (!ok) nox_error_kind(vm, "argument", "light %d is not [x, y, radius, colour]", i);
        lights.push_back(light);
        return ok;
    });
    if (!fine) return 0;
    Lighting lit = lighting(*opaque, lights, ambient);
    nox_new_map(vm);
    std::pair<const char *, Field *> fields[] = {
        {"red", new Field(std::move(lit.red))},
        {"green", new Field(std::move(lit.green))},
        {"blue", new Field(std::move(lit.blue))},
        {"brightness", new Field(std::move(lit.brightness))},
    };
    for (auto [name, field] : fields) {
        push(vm, field, kFieldTag);
        nox_set_field(vm, -2, name);
    }
    return 1;
}

// rl.dijkstra(cost, goals): goals is a list of [x, y] or [x, y, value], or
// a field of start values (infinite where a cell is no goal).
int dijkstraMap(NoxVM *vm, int) {
    Field *cost = fieldArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    if (void *starts = nox_test_userdata(vm, 2, kFieldTag)) {
        push(vm, new Field(dijkstra(*cost, **static_cast<Field **>(starts))), kFieldTag);
        return 1;
    }
    if (!nox_is_list(vm, 2)) return nox_error_kind(vm, "argument", "rl.dijkstra takes a list of goals or a field");
    std::vector<Goal> goals;
    bool fine = readList(vm, 2, [&](int i, int at) {
        int parts = nox_is_list(vm, at) ? nox_len(vm, at) : 0;
        Goal goal;
        bool ok = (parts == 2 || parts == 3) && intItem(vm, at, 0, goal.at.x) && intItem(vm, at, 1, goal.at.y);
        if (ok && parts == 3) {
            nox_push_number(vm, 2);
            nox_get_index(vm, at);
            ok = nox_is_number(vm, -1);
            goal.value = nox_to_number(vm, -1);
        }
        if (!ok) nox_error_kind(vm, "argument", "goal %d is not [x, y] or [x, y, value]", i);
        goals.push_back(goal);
        return ok;
    });
    if (!fine) return 0;
    push(vm, new Field(dijkstra(*cost, goals)), kFieldTag);
    return 1;
}

// rl.chokes(cost): a field of how much blocking each cell cuts off.
int chokeMap(NoxVM *vm, int) {
    Field *cost = fieldArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    push(vm, new Field(chokes(*cost)), kFieldTag);
    return 1;
}

// What everything that is grown or dug takes first: width, height, rng.
// [rng] is null, with the error raised, if they are not such.
struct Ground {
    int width;
    int height;
    Rng *rng;
};
Ground groundArgs(NoxVM *vm, const char *what, int least) {
    Ground ground{nox_check_integer(vm, 1), nox_check_integer(vm, 2), rngArg(vm, 3)};
    if (nox_has_error(vm)) {
        ground.rng = nullptr;
    } else if (ground.width < least || ground.height < least || static_cast<long long>(ground.width) * ground.height > kMaxCells) {
        nox_error_kind(vm, "argument", "%s is at least %d by %d and at most %d cells", what, least, least, kMaxCells);
        ground.rng = nullptr;
    }
    return ground;
}

// rl.blob(width, height, rng): a field with 1 inside a blob, 0 outside.
int newBlob(NoxVM *vm, int) {
    Ground ground = groundArgs(vm, "a blob", 1);
    if (ground.rng == nullptr) return 0;
    push(vm, new Field(blob(ground.width, ground.height, *ground.rng)), kFieldTag);
    return 1;
}

// rl.downhill(distances, x, y): [x, y] of the next step, or nil.
int downhillStep(NoxVM *vm, int) {
    Field *distances = fieldArg(vm, 1);
    int x = nox_check_integer(vm, 2);
    int y = nox_check_integer(vm, 3);
    if (nox_has_error(vm)) return 0;
    std::optional<Point> next = downhill(*distances, {x, y});
    if (!next) return 0;
    pushPoint(vm, *next);
    return 1;
}

// rl.path(cost, x1, y1, x2, y2): a list of [x, y], nil if there is no path.
int findPath(NoxVM *vm, int) {
    Field *cost = fieldArg(vm, 1);
    Point from{nox_check_integer(vm, 2), nox_check_integer(vm, 3)};
    Point to{nox_check_integer(vm, 4), nox_check_integer(vm, 5)};
    if (nox_has_error(vm)) return 0;
    std::vector<Point> steps = path(*cost, from, to);
    if (steps.empty() && from != to) return 0;
    nox_new_list(vm);
    for (Point p : steps) {
        pushPoint(vm, p);
        if (!nox_append(vm, -2)) return nox_error_kind(vm, "memory", "out of memory");
    }
    return 1;
}

// rl.line(x1, y1, x2, y2): a list of [x, y], both ends included.
int straightLine(NoxVM *vm, int) {
    Point from{nox_check_integer(vm, 1), nox_check_integer(vm, 2)};
    Point to{nox_check_integer(vm, 3), nox_check_integer(vm, 4)};
    if (nox_has_error(vm)) return 0;
    if (std::abs(static_cast<long long>(to.x) - from.x) > kMaxCells ||
        std::abs(static_cast<long long>(to.y) - from.y) > kMaxCells) {
        return nox_error_kind(vm, "argument", "the line is too long");
    }
    nox_new_list(vm);
    for (Point p : line(from, to)) {
        pushPoint(vm, p);
        if (!nox_append(vm, -2)) return nox_error_kind(vm, "memory", "out of memory");
    }
    return 1;
}

// Reads the number option [name] of the map at [index] into [option],
// which keeps its default when there is none, or with the error raised.
template <typename Number>
void numberOption(NoxVM *vm, int index, const char *name, Number &option, double min, double max) {
    NoxType type = nox_get_field(vm, index, name);
    if (type == NOX_TYPE_NUMBER) {
        double value = nox_to_number(vm, -1);
        if (value >= min && value <= max) {
            option = static_cast<Number>(value);
        } else {
            nox_error_kind(vm, "argument", "%s must be from %g to %g", name, min, max);
        }
    } else if (type != NOX_TYPE_NIL) {
        nox_error_kind(vm, "argument", "%s must be a number", name);
    }
    nox_pop(vm, 1);
}

// A dungeon as a script gets it: [tiles = field, rooms = [...]].
int pushDungeon(NoxVM *vm, Dungeon result) {
    nox_new_map(vm);
    push(vm, new Field(std::move(result.tiles)), kFieldTag);
    nox_set_field(vm, -2, "tiles");
    nox_new_list(vm);
    for (const Dungeon::Room &room : result.rooms) {
        nox_new_map(vm);
        const std::pair<const char *, int> fields[] = {
            {"x", room.x}, {"y", room.y}, {"width", room.width}, {"height", room.height}};
        for (auto [name, value] : fields) {
            nox_push_number(vm, value);
            nox_set_field(vm, -2, name);
        }
        constexpr const char *kShapes[] = {"rectangle", "cave", "plan"};
        nox_push_string(vm, kShapes[static_cast<int>(room.shape)]);
        nox_set_field(vm, -2, "shape");
        if (room.quarter >= 0) {
            nox_push_number(vm, room.quarter);
            nox_set_field(vm, -2, "quarter");
        }
        if (room.plan >= 0) {
            nox_push_number(vm, room.plan);
            nox_set_field(vm, -2, "plan");
            nox_new_list(vm);
            for (const Dungeon::Mark &mark : room.marks) {
                nox_new_list(vm);
                const char text[2] = {mark.mark, 0};
                nox_push_number(vm, mark.x);
                bool pushed = nox_append(vm, -2);
                nox_push_number(vm, mark.y);
                pushed = pushed && nox_append(vm, -2);
                nox_push_string(vm, text);
                pushed = pushed && nox_append(vm, -2);
                if (!pushed || !nox_append(vm, -2)) return nox_error_kind(vm, "memory", "out of memory");
            }
            nox_set_field(vm, -2, "marks");
        }
        if (!nox_append(vm, -2)) return nox_error_kind(vm, "memory", "out of memory");
    }
    nox_set_field(vm, -2, "rooms");
    return 1;
}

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

// The text option [name] of the map at [index]; empty for none.
std::string textOption(NoxVM *vm, int index, const char *name) {
    std::string text;
    if (nox_get_field(vm, index, name) == NOX_TYPE_STRING) text = nox_to_string(vm, -1, nullptr);
    nox_pop(vm, 1);
    return text;
}

// Plan [i], the map at [at]: false with the error raised.
bool readPlan(NoxVM *vm, int i, int at, const std::string &solid, DungeonPlan &plan) {
    bool fine = nox_is_map(vm, at);
    if (fine) {
        numberOption(vm, at, "weight", plan.weight, 0, 1e9);
        plan.group = textOption(vm, at, "group");
        fine = nox_get_field(vm, at, "rows") == NOX_TYPE_LIST && readList(vm, nox_get_top(vm), [&](int, int row) {
                   if (nox_is_string(vm, row)) plan.rows.emplace_back(nox_to_string(vm, row, nullptr));
                   return nox_is_string(vm, row);
               });
    }
    if (nox_has_error(vm)) return false;
    if (!fine) {
        nox_error_kind(vm, "argument", "plan %d must be [rows = [text, ...], weight = number]", i);
        return false;
    }
    std::string problem = planProblem(plan, solid);
    if (!problem.empty()) nox_error_kind(vm, "argument", "plan %d: %s", i, problem.c_str());
    return problem.empty();
}

// Quarter [i], the map at [at]: false with the error raised.
bool readQuarter(NoxVM *vm, int i, int at, DungeonQuarter &quarter) {
    if (!nox_is_map(vm, at)) {
        nox_error_kind(vm, "argument", "quarter %d must be a map", i);
        return false;
    }
    numberOption(vm, at, "x", quarter.x, 0, kMaxCells);
    numberOption(vm, at, "y", quarter.y, 0, kMaxCells);
    numberOption(vm, at, "width", quarter.width, 0, kMaxCells);
    numberOption(vm, at, "height", quarter.height, 0, kMaxCells);
    numberOption(vm, at, "roomSize", quarter.roomSize, 0, 100);
    numberOption(vm, at, "winding", quarter.winding, 0, 1);
    numberOption(vm, at, "caves", quarter.caves, 0, 1);
    numberOption(vm, at, "planned", quarter.planned, 0, 1);
    quarter.group = textOption(vm, at, "group");
    return !nox_has_error(vm);
}

// rl.dungeon(width, height, rng, options?): [tiles = field, rooms = [...]];
// a room is [x, y, width, height, shape], and one from a plan has its
// plan (the place in the list given) and marks ([x, y, character]) too.
int newDungeon(NoxVM *vm, int argc) {
    Ground ground = groundArgs(vm, "a dungeon", 5);
    if (ground.rng == nullptr) return 0;
    DungeonOptions options;
    if (argc >= 4 && !nox_is_nil(vm, 4)) {
        if (!nox_is_map(vm, 4)) return nox_error_kind(vm, "argument", "rl.dungeon takes a map of options");
        numberOption(vm, 4, "roomTries", options.roomTries, 0, 100000);
        numberOption(vm, 4, "roomSize", options.roomSize, 0, 100);
        numberOption(vm, 4, "winding", options.winding, 0, 1);
        numberOption(vm, 4, "extraDoors", options.extraDoors, 0, 1);
        numberOption(vm, 4, "caves", options.caves, 0, 1);
        numberOption(vm, 4, "planned", options.planned, 0, 1);
        numberOption(vm, 4, "loopLength", options.loopLength, 0, 100000);
        if (nox_get_field(vm, 4, "solid") == NOX_TYPE_STRING) {
            options.solid = nox_to_string(vm, -1, nullptr);
            if (options.solid.find('#') == std::string::npos) options.solid += '#';
            if (options.solid.find('.') != std::string::npos) nox_error_kind(vm, "argument", "'.' is floor in a plan");
        } else if (!nox_is_nil(vm, -1)) {
            nox_error_kind(vm, "argument", "solid must be a string");
        }
        nox_pop(vm, 1);
        if (nox_has_error(vm)) return 0;
        bool fine = listOption(vm, 4, "plans", [&](int i, int at) {
            return readPlan(vm, i, at, options.solid, options.plans.emplace_back());
        });
        fine = fine && listOption(vm, 4, "quarters", [&](int i, int at) {
                   return readQuarter(vm, i, at, options.quarters.emplace_back());
               });
        if (!fine) return 0;
    }
    return pushDungeon(vm, dungeon(ground.width, ground.height, *ground.rng, options));
}

// rl.cavern(width, height, rng, options?): the same of a level that is one
// cave.
int newCavern(NoxVM *vm, int argc) {
    Ground ground = groundArgs(vm, "a cavern", 5);
    if (ground.rng == nullptr) return 0;
    CavernOptions options;
    if (argc >= 4 && !nox_is_nil(vm, 4)) {
        if (!nox_is_map(vm, 4)) return nox_error_kind(vm, "argument", "rl.cavern takes a map of options");
        numberOption(vm, 4, "open", options.open, 0, 1);
        numberOption(vm, 4, "chamber", options.chamber, 1, 99);
        numberOption(vm, 4, "least", options.least, 1, 99);
        numberOption(vm, 4, "chambers", options.chambers, 0, 10000);
        if (nox_has_error(vm)) return 0;
    }
    return pushDungeon(vm, cavern(ground.width, ground.height, *ground.rng, options));
}

struct Method {
    const char *name;
    NoxCFunction function;
    int min;
    int max;
};

template <std::size_t N>
void setMethods(NoxVM *vm, const char *tag, const Method (&methods)[N]) {
    nox_new_map(vm);
    for (const Method &method : methods) {
        nox_push_cfunction(vm, method.function, method.name);
        nox_set_arity(vm, -1, method.min, method.max);
        nox_set_field(vm, -2, method.name);
    }
    nox_set_userdata_fields(vm, tag);
}

}  // namespace

Field *toField(NoxVM *vm, int index) {
    void *data = nox_test_userdata(vm, index, kFieldTag);
    return data != nullptr ? *static_cast<Field **>(data) : nullptr;
}

void openRl(NoxVM *vm) {
    static const Method fieldMethods[] = {
        {"get", fieldGet, 3, 3},
        {"set", fieldSet, 4, 4},
        {"fill", fieldFill, 2, 2},
        {"copy", fieldCopy, 1, 1},
        {"cells", fieldCells, 2, 2},
        {"clone", fieldCopy, 1, 1},
        {"save", fieldSave, 1, 1},
        {"load", fieldLoad, 1, 1},
    };
    setMethods(vm, kFieldTag, fieldMethods);
    nox_set_userdata_access(vm, kFieldTag, fieldAccess, nullptr);

    static const Method rngMethods[] = {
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

    static const NoxFunction functions[] = {
        {"field", newField, 2, 3},
        {"rng", newRng, 0, 1},
        {"fov", fov, 4, 7},
        {"light", light, 2, 3},
        {"dijkstra", dijkstraMap, 2, 2},
        {"chokes", chokeMap, 1, 1},
        {"downhill", downhillStep, 3, 3},
        {"path", findPath, 5, 5},
        {"line", straightLine, 4, 4},
        {"dungeon", newDungeon, 3, 4},
        {"blob", newBlob, 3, 3},
        {"cavern", newCavern, 3, 4},
        {nullptr, nullptr, 0, 0},
    };
    nox_new_library(vm, "rl", functions);
    nox_register_module(vm, "rl");
}

}  // namespace lucerna
