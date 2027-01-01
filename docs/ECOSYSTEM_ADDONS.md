# Reaper Ecosystem Addons (All 11 Repositories Embedded)

Registry: [addons/ecosystem/registry.v1.json](../addons/ecosystem/registry.v1.json)
Master entrypoint: [addons/ecosystem/index.rpr](../addons/ecosystem/index.rpr)
C17 native catalog: `include/reaper/ecosystem_addons.h`, `src/ecosystem_addons.c`

| Addon ID | Source Repository | Layer | Native Target | Role |
|---|---|---|---|---|
| `reaper.addon.dak` | `Ivan-VHS/DAK` | `kernel-and-os-abi` | `dak-dabi64-v1` | OS kernel, Ring 3 process ABI, DABI64 syscall surface, and demand-paging memory model |
| `reaper.addon.dind` | `Ivan-VHS/DIND` | `pipeline-and-orchestration` | `x86_64` | Production build pipeline, stage graph execution, and deterministic artifact delivery |
| `reaper.addon.builder_upt` | `Ivan-VHS/Builder-UPT` | `native-build-system` | `elf64` | Native toolchain builder, target packaging, and reproducible C17/Reaper build manifests |
| `reaper.addon.noi` | `Ivan-VHS/Noi` | `graphics-and-shaders` | `x86_64` | Graphics surface runtime, shader contracts (GLSL IR bridge), and visual composition primitives |
| `reaper.addon.kungen` | `Ivan-VHS/Kungen` | `learning-and-stdlib` | `dak-dabi64-v1` | Standard library documentation, educational runtime examples, and conformance snippets |
| `reaper.addon.sam` | `Ivan-VHS/SAM` | `control-plane-and-merge` | `x86_64` | Safe auto-merge control plane, policy evaluation, and CI gate telemetry integration |
| `reaper.addon.kaskad` | `Ivan-VHS/Kaskad` | `research-and-math-ir` | `x86_64` | Research integrity engine, cascade verification IR, and numerical/differential checks |
| `reaper.addon.ventusample` | `Ivan-VHS/VentuSample` | `audio-dsp-native` | `x86_64` | Low-latency native audio DSP contracts, buffer specs, and deterministic PCM pipeline hooks |
| `reaper.addon.pytyliki` | `Ivan-VHS/Pytyliki` | `hardware-and-low-level-ir` | `elf64` | Hardware register workbench, Kremniy/PTL IR lowering, and bare-metal device descriptors |
| `reaper.addon.oplague` | `Ivan-VHS/OPlague` | `device-safety-and-drivers` | `elf64` | Windows/host device safety guards, OPL policy lowering, and bounded driver inspection |
| `reaper.addon.potreby` | `Ivan-VHS/Potreby` | `game-and-asset-runtime` | `x86_64` | Native game loop contracts, asset integrity verification, and deterministic simulation timing |
