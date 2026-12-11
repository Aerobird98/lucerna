// The `rl` module: the roguelike algorithms of src/core/rl.hpp for scripts.
#pragma once

struct NoxVM;

namespace lucerna {

// Registers the module, so that `import rl;` finds it.
void openRl(NoxVM *vm);

}  // namespace lucerna
