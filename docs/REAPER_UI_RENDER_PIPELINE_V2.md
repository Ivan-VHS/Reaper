# Reaper UI Render Pipeline v2

**Policy:** \`studio/ui_render_pipeline_v2.rpr\`  
**C17 filter API:** \`include/reaper/ui_filters.h\`  
**SVG filter API:** \`include/reaper/ui_svg_filter.h\`  
**GPU device API:** \`include/reaper/ui_gpu.h\`  
**Window hosts:** \`include/reaper/ui_host_x11.h\`, \`include/reaper/ui_host_win32.h\`  
**Optional shaping:** \`include/reaper/ui_text_harfbuzz.h\`

## Implemented in this slice

- **Partial scene rendering:** separate \`ReaperUiPartialRenderer\` ABI clears and clips each dirty rectangle, traverses the retained scene in paint order and submits only nodes intersecting that region. Damage is cleared only after all callbacks and frame completion succeed; failed frames retain damage for retry.
- **CPU effects graph:** bounded RGBA8 processing for Gaussian blur, color matrix, offset, flood, Porter-Duff composition, blend modes, alpha mask, luminance mask and SourceAlpha. Filter graphs are limited to 24 nodes and intermediate image memory is capped at 64 MiB.
- **SVG filter subset:** a bounded parser maps a strict subset of \`<filter>\` primitives into the CPU graph: \`feGaussianBlur\`, matrix-only \`feColorMatrix\`, \`feOffset\`, \`feFlood\`, \`feComposite\` and \`feBlend\`, with named results and \`SourceAlpha\`/ \`SourceGraphic\` references. DTDs, entities, scripts and external URLs are rejected.
- **Native window hosts:** X11 and Win32 window creation, event pumping, input callbacks and dirty-region RGBA8 presentation are provided as optional platform libraries.
- **GPU device bootstrap:** optional Vulkan, Direct3D 11, Direct3D 12 and Metal sources create a real device/queue and exercise a synchronization/command submission path when that platform SDK is available.
- **HarfBuzz shaping:** optional HarfBuzz integration shapes UTF-8 using caller-provided font bytes, direction, script and language and returns glyph IDs, clusters and 26.6 positions. The API reports \`backend-unavailable\` when HarfBuzz development files are absent.
- **Shader sources:** GLSL vertex/fragment/compute, HLSL and Metal shader assets cover basic compositing, blend modes, masks and separable Gaussian blur. CMake compiles GLSL when \`glslc\` and Vulkan are available and HLSL when \`dxc\` is installed.

## Explicit maturity boundaries

This is not yet a production GPU compositor.

The GPU layer currently owns **device discovery, queue bootstrap and synchronization tests only**. It does not create native surfaces or swapchains, allocate presentation textures, build render/compute pipelines, dispatch the included shaders, batch scene nodes or composite into a window. Direct3D and Metal code is platform-gated and is not verified by the Linux build.

The shader files are compiled when toolchains are available, but are not yet bound to runtime pipelines.

The SVG work is a safe, useful **filter subset**, not a complete SVG 2.0 parser/renderer: paths, markers, text, gradients, mesh gradients, clip paths, feMorphology, feTurbulence, feDisplacementMap, feMerge and full filter-region expansion remain unsupported. Unsupported primitives return an error instead of silently rendering incorrectly.

HarfBuzz provides glyph shaping, not font rasterization. FreeType, DirectWrite and CoreText rasterizer/fallback integration, CJK/RTL host font discovery and text editor composition remain separate host services. The fallback selector checks nominal glyph coverage only; it does not claim language-aware fallback policy.

X11 and Win32 are the first native hosts. Wayland and Cocoa are not implemented here. The X11 key callback uses XLookupString; full XIM/IME and dead-key composition are not included. Win32 forwards UTF-16 code units; surrogate composition and IME services remain host integrations.

## Build and checks

The root CMake build detects optional platform SDKs. On Linux, install \`libx11-dev\`, \`libvulkan-dev\` and \`libharfbuzz-dev\` to compile the corresponding adapters. A missing optional SDK disables that adapter and is reported through its availability API.

Focused checks:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-ui-filters-tests reaper-ui-svg-filter-tests reaper-ui-gpu-tests reaper-ui-text-tests reaper-ui-host-x11-tests
ctest --test-dir build --output-on-failure -R 'native-ui-(filters|svg-filter|gpu-device-bootstrap|harfbuzz-optional-contract|host-x11)'
~~~

X11 host tests verify the explicit no-display path and compile the real host API. A live X11 window and GPU surface require a desktop/driver session and are not implied by headless CI.
