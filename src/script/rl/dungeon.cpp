#include "../../core/dungeon.hpp"

#include <string>
#include <utility>

#include "../args.hpp"
#include "parts.hpp"

namespace lucerna {

namespace {

// A dungeon as a script gets it: [tiles = field, rooms = [...]], and which
// quarter each cell is of, if it has any.
int pushDungeon(NoxVM *vm, Dungeon result, bool quartered) {
    static constexpr const char *kShapes[] = {"rectangle", "cave", "plan"};
    nox_new_map(vm);
    setField(vm, "tiles", std::move(result.tiles));
    if (quartered) setField(vm, "quarters", std::move(result.quarters));
    nox_new_list(vm);
    for (const Dungeon::Room &room : result.rooms) {
        nox_new_map(vm);
        setField(vm, "x", room.x);
        setField(vm, "y", room.y);
        setField(vm, "width", room.width);
        setField(vm, "height", room.height);
        setField(vm, "shape", kShapes[static_cast<int>(room.shape)]);
        if (room.quarter >= 0) setField(vm, "quarter", room.quarter);
        if (room.plan >= 0) {
            setField(vm, "plan", room.plan);
            nox_new_list(vm);
            for (const Dungeon::Mark &mark : room.marks) {
                nox_new_list(vm);
                addItem(vm, mark.x);
                addItem(vm, mark.y);
                addItem(vm, std::string_view(&mark.mark, 1));
                nox_append(vm, -2);
            }
            nox_set_field(vm, -2, "marks");
        }
        nox_append(vm, -2);
    }
    nox_set_field(vm, -2, "rooms");
    return 1;
}

// How a whole level or a quarter of it is dug: the options both have.
template <typename Build>
void readBuild(const OptionMap &options, Build &build) {
    options.number("roomSize", build.roomSize, 0, 100);
    options.number("winding", build.winding, 0, 1);
    options.number("caves", build.caves, 0, 1);
    options.number("planned", build.planned, 0, 1);
    options.map("cavern", [&](const OptionMap &cavern) {
        DungeonCavern &made = build.cavern.emplace();
        cavern.number("open", made.open, 0, 1);
        cavern.number("chamber", made.chamber, 1, 99);
        cavern.number("least", made.least, 1, 99);
    });
}

DungeonOptions readOptions(NoxVM *vm, int arg) {
    DungeonOptions made;
    const OptionMap options(vm, arg);
    readBuild(options, made);
    options.number("roomTries", made.roomTries, 0, 100000);
    options.number("extraDoors", made.extraDoors, 0, 1);
    options.number("loopLength", made.loopLength, 0, 100000);
    options.text("solid", made.solid);
    if (made.solid.find('#') == std::string::npos) made.solid += '#';
    if (made.solid.find('.') != std::string::npos) nox_error_argument(vm, arg, "solid must be without '.', the floor of a plan");
    options.maps("plans", [&](int i, const OptionMap &map) {
        DungeonPlan &plan = made.plans.emplace_back();
        map.number("weight", plan.weight, 0, 1e9);
        map.text("group", plan.group);
        map.flag("sure", plan.sure);
        map.read("rows", "a list of strings", [&](int at) {
            return nox_is_list(vm, at) && readList(vm, at, [&](int, int row) {
                       plan.rows.emplace_back(textAt(vm, row));
                       return nox_is_string(vm, row);
                   });
        });
        const std::string problem = planProblem(plan, made.solid);
        if (!problem.empty()) nox_error_argument(vm, arg, "plans[%d] is no plan: %s", i, problem.c_str());
    });
    options.maps("quarters", [&](int, const OptionMap &map) {
        DungeonQuarter &quarter = made.quarters.emplace_back();
        readBuild(map, quarter);
        map.text("group", quarter.group);
    });
    return made;
}

}  // namespace

// rl.blob(width, height, rng): a field with 1 inside a blob, 0 outside.
int newBlob(NoxVM *vm, int) {
    const auto [width, height] = sizeArg(vm);
    Rng *rng = rngArg(vm, 3);
    if (nox_has_error(vm)) return 0;
    push(vm, blob(width, height, *rng));
    return 1;
}

// rl.dungeon(width, height, rng, options?): [tiles = field, rooms = [...]];
// a room is [x, y, width, height, shape], and one from a plan has its
// plan (the place in the list given) and marks ([x, y, character]) too.
int newDungeon(NoxVM *vm, int) {
    const auto [width, height] = sizeArg(vm, 5);
    Rng *rng = rngArg(vm, 3);
    const DungeonOptions options = given(vm, 4) ? readOptions(vm, 4) : DungeonOptions{};
    if (nox_has_error(vm)) return 0;
    return pushDungeon(vm, dungeon(width, height, *rng, options), !options.quarters.empty());
}

}  // namespace lucerna
