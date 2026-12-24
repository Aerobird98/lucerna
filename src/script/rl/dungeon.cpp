#include "../../core/dungeon.hpp"

#include <string>
#include <utility>

#include "../args.hpp"
#include "parts.hpp"

namespace lucerna {

namespace {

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

// A dungeon as a script gets it: [tiles = field, rooms = [...]].
int pushDungeon(NoxVM *vm, Dungeon result) {
    nox_new_map(vm);
    push(vm, std::move(result.tiles));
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

// How the rooms and corridors are, of a whole level or of a quarter of it:
// the options both have, of the map at [at].
template <typename Options>
void readBuild(NoxVM *vm, int at, Options &options) {
    numberOption(vm, at, "roomSize", options.roomSize, 0, 100);
    numberOption(vm, at, "winding", options.winding, 0, 1);
    numberOption(vm, at, "caves", options.caves, 0, 1);
    numberOption(vm, at, "planned", options.planned, 0, 1);
}

// Plan [i], the map at [at]: false with the error raised.
bool readPlan(NoxVM *vm, int i, int at, const std::string &solid, DungeonPlan &plan) {
    bool fine = nox_is_map(vm, at);
    if (fine) {
        numberOption(vm, at, "weight", plan.weight, 0, 1e9);
        plan.group = textOption(vm, at, "group").value_or("");
        fine = nox_get_field(vm, at, "rows") == NOX_TYPE_LIST && readList(vm, nox_get_top(vm), [&](int, int row) {
                   plan.rows.emplace_back(textAt(vm, row));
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
    readBuild(vm, at, quarter);
    quarter.group = textOption(vm, at, "group").value_or("");
    return !nox_has_error(vm);
}

}  // namespace

// rl.blob(width, height, rng): a field with 1 inside a blob, 0 outside.
int newBlob(NoxVM *vm, int) {
    Ground ground = groundArgs(vm, "a blob", 1);
    if (ground.rng == nullptr) return 0;
    push(vm, blob(ground.width, ground.height, *ground.rng));
    return 1;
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
        readBuild(vm, 4, options);
        numberOption(vm, 4, "extraDoors", options.extraDoors, 0, 1);
        numberOption(vm, 4, "loopLength", options.loopLength, 0, 100000);
        options.solid = textOption(vm, 4, "solid").value_or(options.solid);
        if (options.solid.find('#') == std::string::npos) options.solid += '#';
        if (options.solid.find('.') != std::string::npos) nox_error_kind(vm, "argument", "'.' is floor in a plan");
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

}  // namespace lucerna
