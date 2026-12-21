# HopeYouRise — Real-Time Combat Foundation

HopeYouRise uses continuous Q16.16 combat coordinates and a bounded fixed-tick simulation. Fighters do not exchange scheduled turn-based attacks: an attack has startup, active and recovery windows, and it connects only when its directional hit volume intersects an opposing fighter during an active simulation substep.

The native C17 kernel lives in `src/hope_you_rise_combat.c` and its public contract is `include/reaper/hope_you_rise_combat.h`. Reaper-owned command and action policy is declared in `combat_policy.rpr`.

The first increment includes bounded fighter handles, stamina and health, light/heavy/special attacks, dodge, backstep, slide, jump and block, short-term opponent-action memory, fixed arena limits, static obstacles, deterministic agent decisions and a bounded event queue. It deliberately does not claim a renderer, GPU backend, network stack, save system, full 3D physics or platform process/device access.

Build and run the native regression suite from the repository root:

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-hope-you-rise-combat-tests
ctest --test-dir build --output-on-failure -R native-hope-you-rise-combat
```

The C implementation and tests require C17. No Python implementation, test, generator or build step is part of this feature.
