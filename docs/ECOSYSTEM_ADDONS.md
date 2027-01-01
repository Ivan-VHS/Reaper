# Reaper Ecosystem Addons v2 (13 repositories)

Current registry: [registry.v2.json](../addons/ecosystem/registry.v2.json)  
Historical v1 snapshot: [registry.v1.json](../addons/ecosystem/registry.v1.json)  
Master entrypoint: [index.rpr](../addons/ecosystem/index.rpr)  
C17 native catalogue: `include/reaper/ecosystem_addons.h`, `src/ecosystem_addons.c`  
Unified call boundary: `include/reaper/repository_kernel.h`, `src/repository_kernel.c`

| Addon ID | Repository | Layer | Role |
|---|---|---|---|
| `reaper.addon.reaper` | Ivan-VHS/Reaper | language-and-toolchain | Canonical Reaper language, compiler, typed FlowIR, verifier, runtime and Studio |
| `reaper.addon.dak` | Ivan-VHS/DAK | kernel-and-os-abi | OS kernel, DABI64, syscalls, paging, VFS, services and desktop |
| `reaper.addon.pytyliki` | Ivan-VHS/Pytyliki | hardware-and-low-level-ir | Native processor, memory, ISA and bounded hardware mechanisms |
| `reaper.addon.oplague` | Ivan-VHS/OPlague | device-safety-and-drivers | Device inventory, package inspection and guarded driver lifecycle |
| `reaper.addon.ventusample` | Ivan-VHS/VentuSample | audio-dsp-native | Audio generation, DSP, arrangement, mastering and export |
| `reaper.addon.kaskad` | Ivan-VHS/Kaskad | research-and-math-ir | Exact mathematics, cascade transforms and formal research evidence |
| `reaper.addon.sam` | Ivan-VHS/SAM | control-plane-and-merge | Merge policy, queues, decision receipts and GitHub actuation |
| `reaper.addon.kungen` | Ivan-VHS/Kungen | learning-and-stdlib | Curriculum, training, educational reference and safeguarding |
| `reaper.addon.potreby` | Ivan-VHS/Potreby | game-and-asset-runtime | Deterministic fighting-game simulation, combat rules and assets |
| `reaper.addon.dind` | Ivan-VHS/DIND | pipeline-and-orchestration | Creative plans, shots, job graphs and media delivery |
| `reaper.addon.noi` | Ivan-VHS/Noi | graphics-and-media-review | Local media review, looks, lens profiles and motion tools |
| `reaper.addon.builder_upt` | Ivan-VHS/Builder-UPT | native-build-system | Toolchain discovery, guarded builds and artifact packaging |
| `reaper.addon.hope_you_rise` | Ivan-VHS/HopeYouRise | deterministic-game-engine | Reusable deterministic simulation, renderer, input and replay runtime |

## Execution contract

The add-on index and C17 arrays identify domain owners and available integration surfaces. They do not auto-load foreign source or claim that an engine is already executing inside Reaper. Actual calls use `reaper_repository_call_v1` only after the corresponding trusted native provider registers against `ReaperRepositoryProviderV1`, supplies a versioned operation table and passes effect and payload checks. Providers remain contract-only until linked and runtime-tested.
