# NEXT-10 — Reaper GPU Render & Compute

## Known / Inferred / Unknown
- Known: Reaper uses C17; its standard library and conformance examples contain Reaper source modules; native C leaves are built with CMake/CTest.
- Known: DAK owns OS/device integration; Reaper must not claim hardware access.
- Inferred: A C reference tensor kernel plus pure Reaper policy module is the smallest reusable first slice.
- Unknown: Which vendor backends, SDK versions, devices and shader compilers will be qualified by DAK.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Bounded FP32 tensor kernel | Existing C17 build | Matrix/add/ReLU tests | Numeric overflow; strict bounds | High | In progress |
| 2 | FP16/INT8/FP8 conversion | Stage 1 | Round-trip and malformed-buffer tests | FP8 variant ambiguity; pin E4M3FN | High | Ready |
| 3 | Reaper GPU capability module | Language syntax | Contract fixture | Runtime syntax drift; use existing constructs | Medium | Ready |
| 4 | Tensor and inference descriptors | Stage 3 | Shape/scale/deadline tests | Quantization metadata mismatch | High | Ready |
| 5 | Frame reconstruction descriptors | Stage 3 | Temporal/motion/depth tests | Missing frame history | Medium | Predicted |
| 6 | Shader and RT pipeline descriptors | Stage 3 | DXIL/SPIR-V and SBT tests | Backend compiler unavailable | Medium | Predicted |
| 7 | DAK HAL integration | DAK API contract | Callback-backed runtime tests | No production driver adapter | Medium | Predicted |
| 8 | DX12/Vulkan adapter qualification | SDK and target hardware | Device matrix and GPU integration tests | Hardware access unavailable | Low | Predicted |
| 9 | Performance and latency validation | Qualified adapters | Reproducible frame/inference timings | CPU reference is not a speed baseline | Low | Predicted |
| 10 | Release/compatibility review | CI and hardware evidence | ABI review and cross-repo checks | No merge without maintainer approval | Medium | Predicted |

## Current execution boundary
Stages 1–4 are included in this change. Stages 5–10 remain future integration work and must not be represented as shipped hardware behavior.
