// The `rl` module: the roguelike algorithms of src/core for scripts.
#pragma once

#include "../core/cells.hpp"

struct NoxVM;

namespace lucerna {

// The field at [index] of the stack, if a field is there.
Field *toField(NoxVM *vm, int index);

// Registers the module, so that `import rl;` finds it.
void openRl(NoxVM *vm);

}  // namespace lucerna
