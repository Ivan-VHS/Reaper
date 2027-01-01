# Clo Reaper Studio — Reaper Spatial Shell v1

**Product:** Clo Reaper Studio  
**Scene language:** Reaper `.rpr`  
**Native implementation:** C17  
**Windows host:** Win32  
**Spatial geometry ABI:** `include/reaper/ui_spatial.h`  
**Renderer ABI:** `include/reaper/studio_spatial_renderer.h`  
**Scene manifest:** `studio/spatial_shell_scene_v1.rpr`  
**Executable shell policy:** `studio/spatial_shell_v1.rpr`

## Purpose

Replace the flat Win32-painted shell surface with a Reaper-authored spatial scene and a bounded native renderer. Reaper owns the scene values and their validation. C17 owns mesh generation, rasterization and frame-buffer production. Win32 owns only the desktop window, message pump, native editor controls and presentation of the completed frame.

The application UI does not use HTML, CSS, JavaScript, a browser runtime or a web view.

## Scene ownership

`studio/spatial_shell_scene_v1.rpr` is the single source of truth for the renderer's:

- obsidian, graphite, smoked-glass-look, signal-gold and ivory PBR material values;
- key, fill and rim-light directions, colors and intensity;
- camera skew and lift;
- pointer-parallax distance;
- ambient pulse rate and bloom strength;
- hover lift, emissive response, shadow strengths and spring mass/stiffness/damping.

The exact `.rpr` file is embedded as a Win32 RCDATA resource. At startup the host reads the resource bytes and passes them to `reaper_studio_spatial_manifest_parse`. The parser accepts only the declared `export make KEY := value` data subset, enforces a 64 KiB source limit and 512-byte line limit, rejects unknown and duplicate keys, validates all values and commits the output only after the complete manifest passes validation. If resource loading or parsing fails, the host uses the bounded C17 default manifest instead of reading an external file.

The companion `studio/spatial_shell_v1.rpr` is the language-level product contract. It validates PBR materials, rounded extrusion geometry, directional lights, motion states and capability fallbacks using the existing Reaper spatial UI vocabulary.

## Native geometry and visual pipeline

The C17 renderer reuses `reaper_ui_spatial_rounded_rect_mesh`; it does not fake depth by drawing a flat rectangle with a shadow. The shared generator emits closed indexed rounded-rectangle extrusions with bevel rings, normals, tangents and UVs. The Studio renderer projects those triangles, depth-tests them and shades the visible surfaces.

Implemented visual layers:

1. **Chassis depth:** a recessed dark shell with raised command deck and workspace islands.
2. **Panel volume:** separate project rail, source workbench, diagnostic drawer, inspector column and status keel.
3. **Bevel lighting:** edge normals receive warm highlights and a restrained cool fill.
4. **Metal response:** metallic/roughness material values influence diffuse and specular response.
5. **Contact shadows:** bounded, soft falloff under raised surfaces.
6. **Emissive accents:** signal-gold edges feed a small separable glow pass.
7. **Bloom composite:** glow is composited after scene shading in linear RGB before sRGB output conversion.
8. **Pointer depth:** pointer movement shifts scene planes by a small parallax amount.
9. **Spring-driven interaction:** hover state is integrated with a bounded mass/stiffness/damping spring; the resulting amount changes actual button extrusion depth, contact shadow and emissive strength.
10. **Responsive scene topology:** the renderer receives the exact project-tree/inspector visibility decisions from the shared Reaper Studio layout function, so hidden panes do not leave empty spatial panels.
11. **Native command surfaces:** Win32 owner-drawn buttons use rounded clipped gradients, a dark undercut/shadow, a bevel highlight, text shadow and independent keyboard-focus outlines. Native command semantics and tab navigation remain intact.
12. **Reduced motion:** a system-level animation preference disables the refresh timer, parallax, hover springs and ambient pulse.

The image is rendered to a bounded half-resolution software surface (maximum edge 2048), refreshed on a 20 Hz Win32 timer and stretched by the native host. This is a deliberate CPU workload budget, not a GPU frame-rate claim. This is a stylized spatial/2.5D interface renderer intended for an interactive IDE, not a photorealistic glass simulator.

## Honest rendering boundary

This increment is a **C17 software rasterizer**, not yet a production Direct3D or Vulkan compositor.

It does not currently provide physically based transmission/refraction through glass, ray-traced shadows, GPU bloom, MSAA/temporal antialiasing, asynchronous GPU upload, shader pipelines, or measured HDR output. The existing Vulkan/D3D device bootstrap and spatial shader contracts are not evidence of a completed swapchain compositor. The smoked-glass-look panels are shaded opaque materials with highlights and depth; they do not refract content behind them.

The Win32 host still uses native TreeView/RichEdit and command controls for editor interaction, keyboard handling and accessibility. This change replaces the flat background/shell rendering layer and establishes Reaper ownership of the visual material/scene contract. It does not claim that every native control has already been replaced by a fully compiled `.rpr` widget runtime.

## Build and verification

The root CMake target `reaper_ui_spatial` contains the shared mesh generator, strict scene-manifest parser and Studio renderer. The Windows Studio target embeds the `.rpr` manifest resource.

~~~sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-studio-native reaper-ui-spatial-tests reaper-studio-spatial-renderer-tests
ctest --test-dir build -R 'native-ui-spatial-mesh-material-plan|native-studio-spatial-renderer' --output-on-failure
~~~

The renderer tests load the actual Reaper scene manifest, check failure-atomic parsing, verify deterministic frames, confirm pointer parallax changes pixels, verify reduced-motion stability, exercise spring-driven hover, check responsive pane visibility and exercise resize/invalid-input handling. A Windows build and visual review on actual display hardware are still required before calling the shell production-verified.
