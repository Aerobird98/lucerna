#include <algorithm>
#include <cmath>
#include <string_view>
#include <unordered_map>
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

// field->fill(value): every cell; field->fill(value, other, held): those
// where the other field, which may be this one, holds a value; and
// field->fill(values, other): those for whose number in the other field a map
// of numbers has another, which each of them gets.
int fieldFill(NoxVM *vm, int argc) {
    Field *field = fieldArg(vm, 1);
    if (argc == 3 && nox_is_map(vm, 2)) {
        Field *other = fieldArg(vm, 3);
        if (nox_has_error(vm)) return 0;
        std::unordered_map<double, double> values;
        nox_push_nil(vm);
        while (nox_next(vm, 2)) {
            if (!nox_is_number(vm, -2) || !nox_is_number(vm, -1)) return nox_error_kind(vm, "argument", "a map to fill by has a number for a number");
            values[nox_to_number(vm, -2)] = nox_to_number(vm, -1);
            nox_pop(vm, 1);
        }
        // (Cells side by side mostly hold the same: it is looked up once.)
        double last = std::nan("");
        auto found = values.end();
        field->fill(*other, [&](double there) {
            if (there != last) found = values.find(last = there);
            return found == values.end() ? std::nullopt : std::optional(found->second);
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

// The cells of a field that are so, a list of [x, y], row by row.
template <typename Is>
int pushCells(NoxVM *vm, const Field &field, Is is) {
    std::vector<Point> found;
    for (int y = 0; y < field.height(); y++) {
        for (int x = 0; x < field.width(); x++) {
            if (is(x, y)) found.push_back({x, y});
        }
    }
    return pushPoints(vm, found);
}

// field->cells(value?): the cells that hold the value, or if it is left out
// anything but 0.
int fieldCells(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    bool any = !given(vm, 2);
    double value = nox_opt_number(vm, 2, 0);
    if (nox_has_error(vm)) return 0;
    return pushCells(vm, *field, [&](int x, int y) { return (field->at(x, y) == value) != any; });
}

// field->count(x, y, reach, value): how many cells hold the value within
// `reach` of one, itself among them.
int fieldCount(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    int x = nox_check_integer(vm, 2);
    int y = nox_check_integer(vm, 3);
    int reach = nox_check_integer(vm, 4);
    double value = nox_check_number(vm, 5);
    if (nox_has_error(vm)) return 0;
    int found = 0;
    field->about({x, y}, reach, [&](double held) { found += held == value ? 1 : 0; });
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
    if (before->width() != field->width() || before->height() != field->height()) {
        return nox_error_kind(vm, "argument", "a field of %d by %d cells was none of %d by %d", field->width(), field->height(),
                              before->width(), before->height());
    }
    Cells<char> found(field->width(), field->height());
    for (int y = 0; y < field->height(); y++) {
        for (int x = 0; x < field->width(); x++) {
            if (field->at(x, y) != before->at(x, y)) found.about({x, y}, reach, [](char &one) { one = 1; });
        }
    }
    return pushCells(vm, *field, [&](int x, int y) { return found.at(x, y) != 0; });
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
    std::span<const double> cells = field->all();
    for (std::size_t i = 0; i < cells.size();) {
        double value = cells[i];
        std::size_t run = 1;
        auto same = [&](double other) { return other == value || (std::isnan(other) && std::isnan(value)); };
        while (i + run < cells.size() && same(cells[i + run])) run++;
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
    if (!nox_is_list(vm, 1) || !numberItem(vm, 1, 0, width) || !numberItem(vm, 1, 1, height) || width < 1 || height < 1 ||
        static_cast<long long>(width) * height > kMaxCells) {
        return nox_error_kind(vm, "argument", "not what field.save gave");
    }
    std::span<double> left = push(vm, Field(width, height))->all();
    int length = nox_len(vm, 1);
    for (int i = 2; i + 1 < length; i += 2) {
        nox_push_number(vm, i);
        nox_get_index(vm, 1);
        double value = 0;
        bool ok = true;
        if (nox_is_number(vm, -1)) {
            value = nox_to_number(vm, -1);
        } else {
            std::string_view name = textAt(vm, -1);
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
        if (!ok || !numberItem(vm, 1, i + 1, run) || run < 1 || static_cast<std::size_t>(run) > left.size()) {
            return nox_error_kind(vm, "argument", "not what field.save gave");
        }
        std::fill_n(left.begin(), run, value);
        left = left.subspan(static_cast<std::size_t>(run));
    }
    if (!left.empty() || length % 2 != 0) return nox_error_kind(vm, "argument", "not what field.save gave");
    return 1;
}

// field.width, field.height
int fieldAccess(NoxVM *vm, int) {
    Field *field = fieldArg(vm, 1);
    std::string_view name = textAt(vm, 2);
    if (name == "width") {
        nox_push_number(vm, field->width());
    } else if (name == "height") {
        nox_push_number(vm, field->height());
    } else {
        return 0;
    }
    return 1;
}

}  // namespace

// rl.field(width, height, value = 0)
int newField(NoxVM *vm, int) {
    int width = nox_check_integer(vm, 1);
    int height = nox_check_integer(vm, 2);
    double value = nox_opt_number(vm, 3, 0);
    if (nox_has_error(vm)) return 0;
    if (width < 1 || height < 1 || static_cast<long long>(width) * height > kMaxCells) {
        return nox_error_kind(vm, "argument", "a field is 1 to %d cells, not %d by %d", kMaxCells, width, height);
    }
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
        {"cells", fieldCells, 1, 2},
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
