#include <algorithm>
#include <cmath>
#include <string_view>
#include <utility>

#include "../args.hpp"
#include "parts.hpp"

namespace lucerna {

namespace {

// Userdata hold a pointer to the C++ object, deleted by the finalizer.
constexpr const char *kFieldTag = "rl.field";

// field->get(x, y): nil outside the field.
int fieldGet(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    const Point at = cellArg(vm, 2);
    if (nox_has_error(vm) || !field->inside(at)) return 0;
    nox_push_number(vm, field->at(at));
    return 1;
}

// field->set(x, y, value): nothing outside the field.
int fieldSet(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    const Point at = cellArg(vm, 2);
    const double value = nox_check_number(vm, 4);
    if (!nox_has_error(vm) && field->inside(at)) field->at(at) = value;
    return 0;
}

// field->fill(value): every cell; field->fill(value, other, held): those
// where the other field, which may be this one, holds a value; and
// field->fill(values, other): those for whose number in the other field a map
// of numbers has another, which each of them gets.
int fieldFill(NoxVM *vm, int argc) {
    Field *field = fieldArg(vm, 1);
    if (argc == 3 && nox_is_map(vm, 2)) {
        Field *other = fieldArg(vm, 3);
        if (nox_has_error(vm)) return 0;
        ByNumber<double> values(vm, 2, "numbers", [&](int at) { return valueAt<double>(vm, at); });
        if (nox_has_error(vm)) return 0;
        field->fill(*other, [&](double there) {
            const double *value = values.find(there);
            return value == nullptr ? std::nullopt : std::optional(*value);
        });
        return 0;
    }
    double value = nox_check_number(vm, 2);
    if (argc < 3) {
        if (!nox_has_error(vm)) field->fill(value);
        return 0;
    }
    Field *other = fieldArg(vm, 3);
    double held = nox_check_number(vm, 4);
    if (!nox_has_error(vm)) field->fill(*other, [&](double there) { return there == held ? std::optional(value) : std::nullopt; });
    return 0;
}

// field->times(factor): every number so many times what it was; what is
// infinite stays so. The field itself is the result.
int fieldTimes(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    double factor = nox_check_number(vm, 2);
    if (nox_has_error(vm)) return 0;
    for (double &value : field->all()) {
        if (std::isfinite(value)) value *= factor;
    }
    nox_push_value(vm, 1);
    return 1;
}

int fieldCopy(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    push(vm, *field);
    return 1;
}

// The cells of a rectangle that are so, a list of [x, y], row by row.
template <typename Is>
int pushCells(NoxVM *vm, Area area, Is is) {
    std::vector<Point> found;
    for (Point at : area) {
        if (is(at)) found.push_back(at);
    }
    return pushPoints(vm, found);
}

// field->cells(value?, x?, y?, width?, height?): the cells that hold the
// value, or if it is left out anything but 0: all, or those of a rectangle.
int fieldCells(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    bool any = !given(vm, 2);
    double value = nox_opt_number(vm, 2, 0);
    int x = nox_opt_integer(vm, 3, 0);
    int y = nox_opt_integer(vm, 4, 0);
    int width = nox_opt_integer(vm, 5, kMaxCells);
    int height = nox_opt_integer(vm, 6, kMaxCells);
    if (nox_has_error(vm)) return 0;
    return pushCells(vm, field->part(x, y, width, height), [&](Point at) { return (field->at(at) == value) != any; });
}

// field->count(x, y, reach, value): how many cells hold the value within
// `reach` of one, itself among them.
int fieldCount(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    const Point middle = cellArg(vm, 2);
    int reach = nox_check_integer(vm, 4);
    double value = nox_check_number(vm, 5);
    if (nox_has_error(vm)) return 0;
    int found = 0;
    for (Point at : field->about(middle, reach)) found += field->at(at) == value ? 1 : 0;
    nox_push_number(vm, found);
    return 1;
}

// field->changed(before, reach?): the cells that do not hold what they did in
// a field of the same size, and all within `reach` of one.
int fieldChanged(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    Field *before = fieldArg(vm, 2);
    int reach = nox_opt_integer(vm, 3, 0);
    if (nox_has_error(vm)) return 0;
    if (!before->fits(*field)) {
        return nox_error_argument(vm, 2, "a field of %d by %d cells was none of %d by %d", field->width(), field->height(),
                                  before->width(), before->height());
    }
    // (Most often there is none, which is soon told.)
    if (std::ranges::equal(field->all(), before->all())) return pushPoints(vm, {});
    Cells<char> found(field->width(), field->height());
    for (Point at : field->area()) {
        if (field->at(at) == before->at(at)) continue;
        for (Point near : found.about(at, reach)) found.at(near) = 1;
    }
    return pushCells(vm, field->area(), [&](Point at) { return found.at(at) != 0; });
}

// What clone and serial (Nox's snapshots) use: field.clone(field) is
// field->copy(); field.save(field) is plain data, [width, height] and
// then runs of [value, count], with a string for what is no number in JSON;
// field.load(data) makes the field again.
const char *nameOf(double value) {
    if (std::isnan(value)) return "nan";
    return value > 0 ? "inf" : "-inf";
}

int fieldSave(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    if (nox_has_error(vm)) return 0;
    nox_new_list(vm);
    bool room = addItem(vm, field->width()) && addItem(vm, field->height());
    std::span<const double> cells = field->all();
    while (room && !cells.empty()) {
        const double value = cells.front();
        std::size_t run = 1;
        while (run < cells.size() && (cells[run] == value || (std::isnan(cells[run]) && std::isnan(value)))) run++;
        room = (std::isfinite(value) ? addItem(vm, value) : addItem(vm, nameOf(value))) && addItem(vm, run);
        cells = cells.subspan(run);
    }
    return 1;
}

int fieldLoad(NoxVM *vm, int) {
    auto wrong = [&] { return nox_error_argument(vm, 1, "not what field.save gave"); };
    if (!nox_check_type(vm, 1, NOX_TYPE_LIST)) return 0;
    const Point size{itemAt<int>(vm, 1, 0).value_or(0), itemAt<int>(vm, 1, 1).value_or(0)};
    if (!canHold(size)) return wrong();
    std::span<double> left = push(vm, Field(size.x, size.y))->all();
    int next = 2;
    for (; !left.empty(); next += 2) {
        pushItem(vm, 1, next);
        std::optional<double> value = valueAt<double>(vm, -1);
        for (double named : {INFINITY, -INFINITY, NAN}) {
            if (textAt(vm, -1) == nameOf(named)) value = named;
        }
        nox_pop(vm, 1);
        const auto run = static_cast<std::size_t>(std::max(0, itemAt<int>(vm, 1, next + 1).value_or(0)));
        if (!value || run == 0 || run > left.size()) return wrong();
        std::fill_n(left.begin(), run, *value);
        left = left.subspan(run);
    }
    return next == nox_len(vm, 1) ? 1 : wrong();
}

// field.width, field.height
int fieldAccess(NoxVM *vm, int) {
    const Field *field = fieldArg(vm, 1);
    const std::string_view name = textAt(vm, 2);
    if (name != "width" && name != "height") return 0;
    pushValue(vm, name == "width" ? field->width() : field->height());
    return 1;
}

}  // namespace

// rl.field(width, height, value = 0)
int newField(NoxVM *vm, int) {
    const auto [width, height] = sizeArg(vm);
    const double value = nox_opt_number(vm, 3, 0);
    if (nox_has_error(vm)) return 0;
    push(vm, Field(width, height, value));
    return 1;
}

void setFieldMethods(NoxVM *vm) {
    static constexpr Method fieldMethods[] = {
        {"get", fieldGet, 3, 3},
        {"set", fieldSet, 4, 4},
        {"fill", fieldFill, 2, 4},
        {"times", fieldTimes, 2, 2},
        {"copy", fieldCopy, 1, 1},
        {"cells", fieldCells, 1, 6},
        {"count", fieldCount, 5, 5},
        {"changed", fieldChanged, 2, 3},
        {"clone", fieldCopy, 1, 1},
        {"save", fieldSave, 1, 1},
        {"load", fieldLoad, 1, 1},
    };
    setMethods(vm, kFieldTag, fieldMethods);
    nox_set_userdata_access(vm, kFieldTag, fieldAccess, nullptr);
}

Field *push(NoxVM *vm, Field field) { return pushOwned(vm, kFieldTag, std::move(field)); }

Field *toField(NoxVM *vm, int index) { return owned<Field>(nox_test_userdata(vm, index, kFieldTag)); }

Field *fieldArg(NoxVM *vm, int arg) { return owned<Field>(nox_check_userdata(vm, arg, kFieldTag)); }

}  // namespace lucerna
