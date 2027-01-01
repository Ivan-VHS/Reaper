# FrameForge Studio

FrameForge is the Ivan-VHS frame-by-frame animation workbench. The canonical project policy and .rpr orchestration contract live here; the native editor and frame renderer live in DAK's user-space desktop toolchain.

## Authoring model

- Raster cels are independent per-frame drawings grouped into layers.
- Onion-skin previews adjacent cels without including them in final renders.
- Transform tracks use versioned linear, smooth and hold interpolation.
- Projects are stored as dak.frameforge.project.v1 JSON in .ffproj.json files.
- Reaper validates project policy and coordinates domain adapters; it does not own GPU, image memory or codecs.

## Run the contract

Run the Reaper CLI to check and execute applications/frameforge/studio.rpr from the Reaper repository root.

## Native editor

Build the optional dak-frameforge-studio target from DAK's desktop-native CMake project. It provides PNG-sequence export directly; MP4 export uses a locally installed FFmpeg executable found through PATH. No network renderer or remote media service is implied.

See FrameForge ecosystem adoption (docs/FRAMEFORGE_ECOSYSTEM_ADOPTION_V1.md) for ownership and adapter boundaries.
