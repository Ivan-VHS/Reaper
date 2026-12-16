# HopeYouRise — Real-Time Combat Foundation

HopeYouRise uses continuous Q16.16 combat coordinates and a bounded fixed-tick simulation. Fighters do not exchange scheduled turn-based attacks: an attack has startup, active and recovery windows, and it connects only when its directional hit volume intersects an opposing fighter during an active simulation substep.

The native C17 kernel lives in `src/hope_you_rise_combat.c` and its public contract is `include/reaper/hope_you_rise_combat.h`. Reaper-owned command and action policy is declared in `combat_policy.rpr`.

The combat increment includes bounded fighter handles, stamina and health, light/heavy/special attacks, dodge, backstep, slide, jump and block, short-term opponent-action memory, fixed arena limits, static obstacles, deterministic agent decisions and a bounded event queue. The separate C17 presentation leaf now provides caller-owned ARGB8888 atlas sampling, tick-driven frame clips, frame events, camera/pivot transforms, facing mirrors and stable layered drawing. It is a CPU reference path, not a GPU backend, asset decoder, stage compositor, network stack, save system, full 3D physics or platform process/device interface.

Build and run the native regression suite from the repository root:

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-hope-you-rise-combat-tests reaper-hope-you-rise-presentation-tests
ctest --test-dir build --output-on-failure -R 'native-hope-you-rise-(combat|presentation)'
```

The C implementation and tests require C17. No Python implementation, test, generator or build step is part of this feature.


Presentation API and boundaries: [HopeYouRise Sprite and Animation Presentation v1](../../docs/HOPE_YOU_RISE_PRESENTATION_V1.md). Reaper-owned combat-to-motion mapping is in presentation_policy.rpr.
