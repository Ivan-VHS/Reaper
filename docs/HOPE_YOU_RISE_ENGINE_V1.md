# HopeYouRise Engine v1

**Language owner:** Reaper  
**Contract:** \`hope-you-rise.engine/v1\`  
**Source module:** \`stdlib/hope_you_rise.rpr\`  
**Verification:** tree-walk and bytecode VM differential test in \`tests/test_hope_you_rise.py\`

## Purpose

HopeYouRise is the Reaper-native foundation for a high-end 3D game engine. The design aims at the breadth of a modern AAA engine class, while keeping its implementation original and its host/device boundaries explicit.

This first vertical slice makes Reaper responsible for graphics mathematics, camera and projection contracts, scene bounds, asset/material descriptors, generation-qualified entity references, deterministic draw-command validation and frame admission. It does not add parser keywords or change the language ABI.

## Implemented in Reaper

| Area | v1 capability | Evidence |
|---|---|---|
| Numeric foundation | bounded scalar, vector and fixed-format descriptor validation | \`hyr_number_between\`, \`hyr_vec3_valid\` |
| Vector math | create, add, subtract, scale, dot and cross | \`hyr_vec3_*\` |
| 3D transforms | row-major 4×4 identity, multiplication and homogeneous point transform | \`hyr_matrix4_*\` |
| Camera | orthonormal basis validation and view matrix construction | \`hyr_view_matrix\` |
| Projection | perspective and orthographic projection matrix builders | \`hyr_*_projection\` |
| Viewport | target-bounded viewport rectangles | \`hyr_viewport_*\` |
| Visibility foundation | axis-aligned 3D bounds and intersection test | \`hyr_bounds3_*\` |
| Asset contracts | mesh, texture and physically based material descriptors | \`hyr_mesh_valid\`, \`hyr_texture_valid\`, \`hyr_material_valid\` |
| Scene identity | generation-qualified entity handles and monotonic world generations | \`hyr_entity_handle_valid\` |
| Rendering interface | validated draw packets, ordered render batches and bounded frame descriptors | \`hyr_draw_command_valid\`, \`hyr_frame_valid\` |
| Runtime policy | fixed-step profile and frame/backlog admission | \`hyr_profile_valid\`, \`hyr_frame_admissible\` |

Matrices are row-major and use column-vector multiplication. The perspective projection helper accepts a precomputed vertical focal scale (normally \(1 / \tan(\mathrm{FOV}_y / 2)\)); it deliberately does not hide transcendental math or a platform math dependency. Camera basis vectors must be unit length and mutually orthogonal within the documented numeric tolerance.

The API uses explicit \`["OK", value]\` / \`["ERR", code]\` results for constructors and operations that can reject input. Validators return booleans. All resource and draw identifiers are bounded, and entity handles include a nonzero generation to prevent stale-slot reuse.

## Runtime boundary

HopeYouRise currently produces and validates render intent. It does **not** yet open a window, allocate GPU memory, compile shaders, load files, rasterize triangles, present a frame, or execute a physics solver. Those operations require qualified native mechanisms and explicit host capabilities.

The intended ownership split is:

- **Reaper:** scene meaning, math, camera/projection logic, resource metadata, frame policy, deterministic command ordering, tooling and gameplay logic.
- **Pytyliki:** bounded native rendering/physics mechanisms where hardware-facing code is needed, with a versioned ABI and target qualification.
- **DAK / trusted platform host:** window/display lifecycle, device discovery, permission grants, GPU queue submission, memory mapping and presentation.

A render packet is data, not permission. The host must independently validate world/resource generations, bounds, formats, synchronization and capability grants before touching a device.

## Engine roadmap

1. Native display/window and GPU device adapter; explicit swapchain, surface loss and device recovery.
2. Shader and pipeline system: versioned shader assets, reflection, pipeline cache and hot-reload transactions.
3. Real renderer: depth pre-pass, clustered lighting, physically based shading, HDR, post-processing, shadows and temporal anti-aliasing.
4. Scene runtime: archetype/component storage, spatial hierarchy, frustum/occlusion culling and streaming.
5. Physics and character movement with deterministic fixed-step fixtures; navigation and animation graph.
6. Audio scene, particles, terrain, foliage, cinematic tools, editor integration and profiling.
7. Packaging, import pipeline, asset cooking, mod admission, replay and multiplayer adapters.

Each roadmap item needs implementation, backend qualification, positive/negative/boundary tests and measured performance before it is marked implemented. No CryEngine code or proprietary assets are copied.

## Verification

Run:

\`\`\`sh
python -m unittest tests.test_hope_you_rise -v
\`\`\`

The test executes the same Reaper source module on the tree-walk runtime and bytecode VM. It verifies vector and matrix operations, camera/projection construction, viewport and bounds checks, asset/material descriptors, draw ordering, stale-world rejection and frame-budget admission. This is a Reaper runtime parity check for the implemented policy/math slice; it is not evidence of native GPU rendering or full engine parity.
