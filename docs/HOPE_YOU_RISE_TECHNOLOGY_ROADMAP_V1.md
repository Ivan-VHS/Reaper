# HopeYouRise Technology Roadmap v1

**Owner:** Reaper
**Product:** HopeYouRise
**Contract family:** `hope-you-rise.* / v1`
**Status:** executable Reaper validation contracts added; native render, asset I/O and platform execution remain unqualified.

## Direction

HopeYouRise is a compact, data-oriented 2D/3D engine foundation. It shares one world, transform model, camera family, visibility model and render-intent queue across sprites, tilemaps, vector layers, meshes and Gaussian splats. Optional capabilities are loaded as feature packs; an application does not pay for an editor, codec, neural model or platform adapter it does not use.

The engine is not a clone of a legacy all-in-one editor. Reaper owns the language-level semantics, scene contracts, deterministic gameplay logic and render intent. Trusted native providers own actual device work. The engine must be usable offline, with local assets and local build tools; network access is never a hidden runtime dependency.

## What exists in this increment

The original HopeYouRise v1 core in `stdlib/hope_you_rise.rpr` supplies vector and matrix math, camera/projection construction, viewport and AABB checks, mesh/texture/material descriptors, generation-qualified entity handles, render packets and frame admission.

This increment adds `stdlib/hope_you_rise_pipeline.rpr`:

| Contract | What it validates | What it does not do |
|---|---|---|
| SoA render-scene table | Parallel entity/transform/resource/material/visual/layer columns, ordered stable slots, matching cardinality; a render-facing projection of the simulation world | Replace DAK's canonical ECS, allocate simulation storage or execute gameplay systems |
| Pipeline lifecycle | Target, shader/layout/variant digests, compiler/provider generation, queued → compiling → ready/fail/stale/retire transitions | Compile or execute GPU shaders |
| Pipeline replacement | Compatible layout and target, matching provider generation, newer ready candidate | Swap a native pipeline or wait on GPU fences |
| Asset package | Manifest shape, chunk identity, aligned non-overlapping byte ranges, stored/decoded budgets | Read, decompress, authenticate or upload files |
| Streaming queue | Package generation, stable request IDs, priority/deadline order and transfer budgets | Start I/O or DMA |
| Gaussian splat descriptor | glTF extension identity, count, coordinate profile and explicit compression choice | Decode, sort or render splats |
| Neural pass descriptor | Model digest shape, dimensions, local-only execution, replay policy and fallback | Run inference, denoise or upscale frames |

All digest fields in the Reaper module are shape-checked descriptors. The trusted provider must calculate and verify the digest against the actual bytes. A policy record is not a device capability, file handle or executable command.

## Runtime shape

```text
.rpr gameplay + scene data
          |
          v
 Reaper semantic scene / SoA tables
          |
          v
 deterministic RenderIR + asset requests
          |
          +-------------------+
          |                   |
          v                   v
  visibility / ordering   asset stream planner
          |                   |
          v                   v
  render packets          verified asset chunks
          |                   |
          +---------+---------+
                    |
                    v
        versioned native provider ABI
                    |
          +---------+----------+
          |         |          |
        WebGPU   Vulkan/D3D12  Metal/GLES
          |         |          |
          +---------+----------+
                    |
               display host
```

This is a target architecture, not a statement that these native providers already exist. The initial native vertical slice should be one real provider and one conformance target, not multiple stub backends.

## Rendering: one world, different draw paths

- **2D:** sprites, atlas regions, tilemaps, vector primitives, screen-space overlays and parallax layers.
- **2.5D:** 2D geometry with normal/depth data, shared camera transforms, shadows and post-process participation.
- **3D:** mesh instances, physically based materials, instancing, depth-tested transparency, clustered light lists and shadow maps.
- **Gaussian splats:** a separate splat draw class in the same scene and camera space, composited with polygonal geometry under an explicit ordering/transparency policy.

The render scene contract uses structure-of-arrays columns rather than per-entity virtual object graphs. It is **not a second authoritative ECS**: DAK's existing C17 Game Engine Core remains the owner of simulation entities, fixed-step state, input/event queues and render/audio intent. HopeYouRise consumes a generation-bound snapshot/projection of that world for rendering. Systems consume only the columns they need. Stable entity handles include generations; resource IDs are resolved by generation-aware provider tables. Sorting and culling operate on compact draw records, not editor objects.

## GPU provider and WebGPU strategy

WebGPU is the primary portable API contract for browser and suitable native targets. It is not the only backend and it is not assumed to exist on every browser, driver or device. At the date of this plan, the W3C WebGPU document is a Candidate Recommendation Draft and MDN describes the API as having limited availability. Runtime feature detection and a tested fallback are mandatory.

Target order:

1. WebGPU provider and its capability/format query contract.
2. Native Vulkan, Direct3D 12 and Metal providers behind the same RenderIR/resource ABI.
3. GLES 3 / WebGL 2 fallback profile for constrained targets, with an explicit feature downgrade matrix.
4. CPU/reference renderer for offline tests, thumbnails and contract debugging.

Do not pretend that browser WebGPU, native WebGPU, WebAssembly and WASI are one ABI. Browser builds require browser bindings and web security constraints. Native application builds use platform providers. WASM is a compact distribution/execution target for supported gameplay modules; WASI is a separate host interface and must be versioned independently.

References: [W3C WebGPU](https://www.w3.org/TR/webgpu/), [MDN WebGPU](https://developer.mozilla.org/en-US/docs/Web/API/WebGPU_API).

## Shader pipeline and hot reload

A shader package carries source or binary format, entry points, stage, reflected bindings, specialization constants, feature requirements, compiler version and SHA-256 provenance. The pipeline cache key includes:

- shader digest and entry-point/stage identity;
- resource-layout digest and specialization/variant digest;
- target API and negotiated feature set;
- shader compiler version;
- provider/device identity and generation.

Compilation happens asynchronously in the provider. The game thread never waits for an unbounded compile operation. A pipeline is publishable only after compile, validation and provider-side creation succeed. On hot reload, the old ready pipeline remains active while the candidate is compiling. The provider swaps only after the candidate is compatible and GPU lifetime/fence rules permit retirement of the old object. Failure leaves the last known-good pipeline active.

The Reaper transition and compatibility helpers validate policy only; they do not implement asynchronous work, a cache, GPU fences or native object destruction.

## Asset delivery and streaming

The package format uses a small text manifest plus independently addressable chunks. Each chunk has a stable ID, offset, stored/decoded size, alignment, priority, compression profile and content digest. The loader must validate the manifest before reading payloads; ranges must not overlap, decoded sizes must stay within caller-selected budgets, and decompression must be bounded.

Texture profile:
- KTX2 as the transport/container format.
- Basis Universal ETC1S/UASTC as portable supercompression/transcoding paths.
- Select BCn, ASTC, ETC2 or uncompressed formats from actual device capability evidence.
- Keep source/import metadata so texture cooking can be reproduced.

Geometry profile:
- glTF as the portable interchange source.
- meshopt compression/filters for eligible geometry streams.
- Stream coarse LOD first, then refine from explicit visibility/priority requests.
- Preserve collision/navigation data separately from render-only detail.

Audio and world data:
- Stream audio banks and world cells in independently bounded chunks.
- Keep audio ownership with VentuSample; game runtime asks for versioned audio resources rather than embedding a second DSP engine.
- World cells use deterministic IDs, dependency lists and explicit unload/recovery policies.

References: [KTX-Software / Basis Universal](https://github.com/KhronosGroup/KTX-Software), [glTF](https://www.khronos.org/gltf/).

## Gaussian Splatting

Use the ratified glTF `KHR_gaussian_splatting` extension as the base scene interchange contract. Treat SPZ compression as an optional experimental codec profile until its own format/version and interoperability requirements are separately qualified. The renderer must keep splat bounds, sorting, opacity and color-space rules explicit, and must provide a measurable fallback: omit splat objects, use a pre-rendered impostor, or use a polygonal proxy.

The splat loader must reject unsupported extension versions and never infer a private format from a file suffix. Splat assets remain optional feature packs so small 2D games do not acquire their decoder.

Reference: [Khronos KHR_gaussian_splatting](https://registry.khronos.org/glTF/extensions/2.0/Khronos/KHR_gaussian_splatting/).

## Neural rendering

Neural upscaling, temporal reconstruction and denoising are optional post-process providers, not mandatory engine dependencies. The default is local-only inference with an explicit model digest, resolution contract, history generation and deterministic/replay mode. The provider must declare memory, latency and device requirements before activation.

A neural result is excluded from deterministic replay unless the provider can guarantee repeatable outputs for the pinned model, weights, runtime and target. Otherwise the replay profile disables the neural pass or records a non-authoritative visual stream separately from gameplay state. The fallback is a native spatial upscaler, lower internal resolution or disabling the pass. No network/cloud model is used implicitly.

## Editing, procedural content and replay

- Hot reload is transactional: preserve last known-good scene, gameplay state and assets until all candidate resources validate.
- Scene files, manifests, materials, input maps and procedural rules are text-first and merge-friendly; large binary payloads are content-addressed.
- Procedural worlds use versioned rules and explicit seeds. A seed plus rule version must reproduce the same generated logical world.
- Replay records input events, fixed-step ticks, random seeds and versioned state checkpoints. It stores checksums and source/build identity so a mismatch is diagnosable. GPU timing and nondeterministic visual effects are not part of authoritative simulation state.
- AI-assisted asset creation is an offline authoring helper. Every generated/imported asset still passes the same validators for dimensions, channels, byte budgets, collision metadata, references, provenance and redistribution/license metadata.

## Small-build policy

Do not claim a fixed “few megabytes” target before measuring a real minimal game. Establish per-platform budgets from reproducible release builds and track:

1. empty runtime and smallest playable sample;
2. code, provider, codec and asset sizes separately;
3. startup-to-first-frame and shader warm-up time;
4. peak resident memory and GPU memory;
5. streamed bytes and hitch duration;
6. p50/p95/p99 frame time on declared hardware.

Editor, profiler, importers, optional codecs, sample content and neural weights are not part of the default player bundle. Enable dead stripping, LTO and symbol reduction only where they preserve reproducibility and diagnostics. Feature manifests decide what gets linked or packaged; no hidden downloads are allowed.

## Repository ownership

| Repository | Owns | First implementation gate |
|---|---|---|
| Reaper | HopeYouRise contracts, scene semantics, RenderIR, gameplay logic, shader/package metadata, deterministic replay policy and Studio tooling | Tree-walk/VM conformance, schemas, diagnostics and examples |
| Pytyliki | Portable native ABI, memory/transfer primitives, asset decoder adapters, CPU fallbacks and measured native render/physics kernels | Existing backend binding is generic; a HopeYouRise provider is new work. Deliver one real native provider/decoder with bounds, sanitizer and performance tests |
| DAK | Canonical C17 game simulation/ECS, world generations, fixed-step runtime, input/event queues, render/audio intent, window/display lifecycle, device discovery and capability enforcement | Preserve the current 2D runtime as simulation authority; add a render snapshot bridge, then a qualified host surface/device provider; kernel maturity must not be overstated |
| VentuSample | Audio generation/DSP and versioned audio assets | Explicit game-audio resource bridge; current audio engine remains offline |

Do not duplicate a renderer in Reaper and DAK. Reaper produces validated intent; a trusted provider executes it. Hardware descriptions never grant privilege.


## Integration with the existing DAK game runtime

DAK already has a distinct C17 game-runtime track. Its original core owns a deterministic 2D world, Q16.16 fixed-step simulation, generation-safe entity handles, bounded input/event queues and render/audio intent. The wider DAK runtime-services work adds separately qualified ECS/SoA, a 2D scene graph, a render-pass DAG, resource lifecycle, input, replay and related services; it is still a partial set of vertical slices, not a production renderer.

HopeYouRise must not fork or replace that simulation ECS. The bridge is one-way and versioned:

1. DAK commits a simulation tick and emits a stable, generation-bound render snapshot.
2. Reaper/HopeYouRise maps the snapshot into the render-facing SoA scene table and validates transforms, camera, resources, layers and asset references.
3. HopeYouRise emits ordered, API-neutral render intent and streaming requests.
4. A DAK host service validates session/device generations and capabilities, then hands accepted work to a qualified Pytyliki/native provider.
5. Present/complete/failure receipts return as evidence; they do not retroactively mutate authoritative simulation state.

Q16.16 simulation remains deterministic and authoritative. Any interpolation, floating-point projection or neural visual pass is presentation-only. An unsupported GPU feature must not change gameplay state or tick results.

Relevant repository sources: [DAK Game Engine Core](https://github.com/Ivan-VHS/DAK/blob/main/docs/DAK_GAME_ENGINE_CORE_V1.md), [DAK runtime-services integration PR #410](https://github.com/Ivan-VHS/DAK/pull/410), and [Pytyliki native backend binding](https://github.com/Ivan-VHS/Pytyliki/blob/main/docs/REAPER_BACKEND_BINDING_V1.md). The runtime-services PR is still a draft; it is a design/implementation track, not a completed engine release.

## Delivery gates

| Phase | Deliverable | Acceptance evidence |
|---|---|---|
| A — contracts | SoA scenes, pipeline lifecycle, package/chunk manifests, stream ordering, splat and neural effect descriptors | Tree-walk/VM differential tests; positive, negative and overflow fixtures |
| B — CPU/reference | deterministic scene traversal, visibility, RenderIR serialization and tiny 2D reference sample | repeatable render packet hashes and reproducible release artifact |
| C — first native target | one WebGPU-capable host or native provider, real triangle/sprite, resource lifetime and device-loss path | backend conformance, validation-layer clean run and frame capture |
| D — asset path | KTX2/Basis, glTF/meshopt, chunked streaming and LOD admission | corrupt-input fuzzing, decompression budgets, no-overlap and latency measurements |
| E — iteration | shader cache, async compile, transactional hot reload, editor inspectors | no game-thread compile wait, last-good retention and stale-generation rejection |
| F — advanced visuals | Gaussian splat draw path, local neural upscale/denoise | format fixtures, deterministic fallbacks, VRAM/latency/quality evaluation |
| G — shipping | target packaging, offline install, size/perf regression gates | clean-machine builds, checksums, startup/first-frame and p95/p99 budgets |

A phase advances only when source, tests, CI and target evidence agree. A contract or roadmap entry alone never promotes a capability to “implemented”.

## Verification

Run the existing core test and the new contract test:

```sh
python -m unittest tests.test_hope_you_rise tests.test_hope_you_rise_pipeline -v
```

The new suite runs the same contract source on the Tree-walk and VM engines. It validates only Reaper-side descriptions and policies. It does not establish that GPU rendering, shader compilation, streaming, splat decoding, neural inference or native platform integration is complete.


## Native engine milestone — C17 systems v1

This milestone adds executable HYR code rather than only Reaper-side descriptors.

| Native slice | Source/API | Acceptance coverage | Boundary |
|---|---|---|---|
| Fixed-point scene graph | `hyr_scene.h`, `scene.c` | Parent composition, generation checks, cycle rejection, overflow and transactional world-matrix publication | No rotation/quaternion/skin hierarchy yet |
| Projection math | `HyrMat4`, orthographic/perspective constructors | Q16.16 matrix and homogeneous point projection tests | Does not create a GPU camera/render pass |
| 3D collision narrow phase | `hyr_collision.h`, `collision.c` | AABB validation, strict intersection, deterministic minimum-penetration axis and overflow rejection | Contact evidence only; no impulse/rigid-body solver |
| Animation timeline | `hyr_animation.h`, `animation.c` | Once/loop/ping-pong, frame events, bounded advance and no-partial-write buffer behavior | Sprite clip clock only; no skeletal blend graph/IK |
| Quality gate | `hyr-native.yml` | Strict C17 warnings-as-errors, standalone CMake/CTest, ASan and UBSan | CI result must be checked on the exact PR head |

Build command:

```sh
cmake -S hyr -B build/hyr -DBUILD_TESTING=ON -DHYR_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

This milestone does not promote GPU rendering, asset decoding/streaming, audio, 3D contact solving, full skeletal animation, editor tooling, networking or platform providers to implemented status.
