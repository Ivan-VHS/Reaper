# HopeYouRise (HYR)

HYR is a native C17 game-runtime foundation hosted in Reaper. It provides a caller-owned, fixed-capacity entity world; generation-checked handles; Q16.16 fixed-step motion; bounded AABB collision-pair reporting; and a deterministic ARGB software rectangle renderer with camera offset, zoom, clipping and layer ordering.

Build and test independently:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr
ctest --test-dir build/hyr --output-on-failure
```

The runtime performs no allocation and has no third-party dependency. The host owns memory, input acquisition, window creation and presentation. The software renderer is a working fallback, not a GPU backend. Texture loading, 3D rasterization, narrow-phase contact response, scene serialization, editor, networking and native Vulkan/OpenGL providers are not claimed as implemented.

The wider repository ecosystem is adapted through contracts, not copied wholesale: Reaper owns game-domain policy and orchestration; Pytyliki/DAK own qualified native device and OS mechanisms; OPlague contributes read-only hardware/performance evidence; Kaskad contributes bounded mathematical validation; MEMENTO/Ynifed are future persistence/resource adapters; VentuSample audio stays outside the engine; SAM's model runtime is not imported without a defined asset/provider ABI.
