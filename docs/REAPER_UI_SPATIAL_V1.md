# Reaper Spatial UI v1

**Contract:** reaper.ui-spatial.v1  
**Primary language:** Reaper .rpr  
**Native core:** C17 (include/reaper/ui_spatial.h, src/ui_spatial.c)  
**Reference shaders:** GLSL 4.50 (shaders/ui_spatial.*)  
**Status:** procedural UI mesh, PBR material/light/environment validation, render-capability selection and native regression tests are implemented. The Vulkan device/backend, render-pass submission, acceleration-structure lifecycle and native host adapters remain separate implementation gates.

## Purpose

Spatial UI is an extension of the existing Reaper retained scene, not a second widget toolkit. Reaper continues to own node identity, layout, interaction policy, accessibility, application state and action authorization. A spatial renderer consumes the resolved scene and creates GPU-facing geometry and draw packets. A host still owns the OS window, input pump, GPU device/swapchain, display/DPI events, frame scheduling and platform accessibility bridge.

The first increment establishes a testable boundary between those responsibilities. It does not claim that a .rpr material declaration can create Vulkan objects by itself, that the Vulkan SDK is bundled with Reaper, or that every existing application now uses a 3D renderer.

## Implemented native core

- A bounded C17 generator creates a closed, indexed extruded rounded rectangle. It emits bevel rings, normalized normals, tangents, UVs, material slots and 32-bit triangle indices into caller-owned buffers. There is no allocator or hidden ownership transfer in the generator.
- The mesh is capped at 32 corner segments, 1,058 vertices and 3,168 indices. Bevel, straight-wall and top-cap surfaces use separate vertex strips so their normals do not get averaged across a hard material edge. When bevel depth reaches half the extrusion depth, the top and bottom bevels meet directly without a zero-height wall. Invalid dimensions, radius/bevel relationships, non-finite values and undersized buffers fail explicitly. Output counts are preserved on failure.
- PBR material validation covers linear albedo, metallic weight, perceptual roughness [0.04, 1], ambient occlusion and bounded emissive values. Directional-light and environment descriptors are also validated. Texture IDs are opaque host-owned handles; the core does not load image files or issue GPU commands.
- The capability planner selects Vulkan 1.3 PBR only when Vulkan 1.3, descriptor indexing and image-based lighting are all reported. Shadows prefer ray tracing, then VSM, then PCF. Text prefers MSDF, then SDF, then the native host font path. Compute animation and HDR compositing are admitted only when reported by the host.
- The planner records degraded features rather than pretending unsupported hardware capabilities are active. With no suitable Vulkan path, the existing native renderer remains responsible for a non-spatial fallback.
- The GLSL reference set contains a transformed mesh vertex stage, Cook–Torrance GGX direct/IBL shading, PCF and VSM shadow sampling, MSDF text coverage and a bounded compute spring step.

## .rpr authoring surface

frameworks/ui_spatial_v1.rpr describes material values, light/environment contracts, shadow admission, renderer selection, button-state extrusion and geometry bounds using existing Reaper functions and values. No new keywords or tag syntax are introduced, so existing lexer/parser ownership is preserved.

A material envelope is [albedo_rgb, metallic, perceptual_roughness, ambient_occlusion, emissive_rgb] with optional normal_map_asset and ao_map_asset keys at positions six and seven. Asset keys must remain inside assets/ or ./; traversal and absolute paths are rejected.

Example values for a Sovereign Gold surface:

~~~text
[
  [0.546, 0.352, 0.100],
  0.95,
  0.25,
  1.0,
  [0.0, 0.0, 0.0],
  "assets/tex_gold_brushed_normal.png",
  "assets/tex_button_ao.png"
]
~~~

Albedo values are linear RGB rather than display-encoded sRGB. The matching C ABI uses ReaperUiSpatialMaterial; a host resolves local asset keys to the opaque normal_texture_id and ao_texture_id fields. Device resource handles are assigned only by a trusted host adapter.

## Reaper language surface

stdlib/uiux.rpr now exports a stable spatial UI vocabulary:
- spatial_material_valid: validates linear albedo, metallic weight, roughness, AO and emissive values.
- spatial_light_valid and spatial_environment_valid: validate directional lighting and local environment descriptors.
- spatial_geometry_valid: validates bounded extruded rounded-rectangle dimensions.
- spatial_button_state: maps hover/press states to extrusion depth and emissive values while honoring reduced motion.
- spatial_render_plan: produces a capability-gated Vulkan/RT/VSM/PCF/MSDF/SDF/compute/HDR plan.
- spatial_scene_valid: validates bounded geometry/material/light collections.

The API is implemented with the current Reaper grammar (import, export craft, make, when, each, yield and assert). It does not add a keyword-only mini-language that competes with the parser. The executable language example is examples/spatial_ui_showcase.rpr; it covers both native fallback and an explicitly capable Vulkan path. Importing the module does not create a GPU device or imply that the host has initialized one.
## Renderer pipeline contract

A conforming Vulkan adapter is expected to perform these stages in order:

1. Resolve Reaper scene layout and visibility on the CPU.
2. Generate or reuse procedural meshes and write them to a bounded staging/ring allocation.
3. Build per-frame draw packets; batch compatible geometry and material descriptors.
4. Render opaque geometry to the UI depth/material target and produce shadow inputs.
5. Shade with GGX/IBL; use RT soft shadows when the ray-tracing pipeline is actually initialized, otherwise VSM or PCF.
6. Render MSDF/SDF text and transparent overlays with premultiplied alpha.
7. Apply emissive-only bloom, then composite the UI layer over the viewport in linear/HDR space.
8. Tone-map and present after compositing, so gold/highlights are not clipped before blend.

The reference shader files are source inputs for this adapter, not evidence of a completed Vulkan render pass. The current C17 library does not call Vulkan, allocate descriptors, compile SPIR-V, load IBL probes, create a ray-tracing acceleration structure or synchronize a GPU queue.

## Explicit non-claims

- No claim of a shipped Vulkan 1.3 renderer or RT soft shadows is made by this increment.
- The ray-tracing option in the capability plan is an admission result; an adapter must still build and verify its RT pipeline. The provided fragment shader covers VSM/PCF fallback paths.
- GPU compute animation is a shader reference plus a capability contract; buffer rotation, fences, queue ownership and dispatch scheduling belong to the Vulkan adapter.
- GLSL compilation/SPIR-V validation and GPU timing are required before a shader backend is called production-ready.
- The requested <2 ms at 4K target is a profiling target, not a measured result.
- Native, Slint, Qt, Tk and other product hosts are not silently replaced. Each one needs a real adapter and keyboard, pointer, DPI, accessibility and visual-regression tests.

## Build and verification

~~~sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper_ui_spatial reaper-ui-spatial-tests
ctest --test-dir build -R native-ui-spatial-mesh-material-plan --output-on-failure
~~~

The focused test covers bevelled and non-bevelled geometry, unit normals, index bounds, failure-atomic output counts, invalid material ranges, light/environment validation and renderer/shadow/text/animation fallbacks. Sanitizer verification is also available with the repository's normal C17 sanitizer configuration.

## Portfolio integration rule

Product repositories keep their current renderer and domain semantics. They may consume this contract only through a versioned Reaper package/ABI and an explicit host adapter. A product UI profile is a declaration of intent; it is not proof of geometry generation, PBR shading or GPU submission. Kaskad, Kungen and Noi do not gain a generic application UI as a side effect: their repository boundaries remain authoritative.
