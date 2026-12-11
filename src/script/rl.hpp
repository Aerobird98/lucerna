// The `rl` module: the roguelike algorithms of src/core/rl.hpp for scripts.
#pragma once

struct NoxVM;

namespace lucerna {

class Field;

// The field at [index] of the stack, if a field is there.
Field *toField(NoxVM *vm, int index);

// Registers the module, so that `import rl;` finds it.
void openRl(NoxVM *vm);

}  // namespace lucerna
