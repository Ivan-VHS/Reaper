# Reaper Unified Ecosystem Core (`reaper.ecosystem-core.v1`)

All **11** `Ivan-VHS` repositories are bound as core subsystems of the Reaper language:

| Core Subsystem | Addon ID | Source Repository | Native Target | Purpose |
|---|---|---|---|---|
| `kernel_abi` | `reaper.addon.dak` | `Ivan-VHS/DAK` | `dak-dabi64-v1` | Core OS ABI, syscalls, Ring 3 process model, and VM memory contract |
| `pipeline` | `reaper.addon.dind` | `Ivan-VHS/DIND` | `x86_64` | Core deterministic build and artifact pipeline graph |
| `builder` | `reaper.addon.builder_upt` | `Ivan-VHS/Builder-UPT` | `elf64` | Core native toolchain builder and target packaging |
| `graphics` | `reaper.addon.noi` | `Ivan-VHS/Noi` | `x86_64` | Core graphics surface and shader IR contract |
| `stdlib_learning` | `reaper.addon.kungen` | `Ivan-VHS/Kungen` | `dak-dabi64-v1` | Core stdlib reference examples and conformance guides |
| `control_plane` | `reaper.addon.sam` | `Ivan-VHS/SAM` | `x86_64` | Core CI gate policy and merge control plane |
| `math_ir` | `reaper.addon.kaskad` | `Ivan-VHS/Kaskad` | `x86_64` | Core cascade verification IR and numerical parity checks |
| `audio_dsp` | `reaper.addon.ventusample` | `Ivan-VHS/VentuSample` | `x86_64` | Core deterministic audio DSP and PCM buffer contracts |
| `hardware_ir` | `reaper.addon.pytyliki` | `Ivan-VHS/Pytyliki` | `elf64` | Core bare-metal MMIO descriptors and PTL hardware IR |
| `device_safety` | `reaper.addon.oplague` | `Ivan-VHS/OPlague` | `elf64` | Core host device safety guards and OPL policy lowering |
| `simulation` | `reaper.addon.potreby` | `Ivan-VHS/Potreby` | `x86_64` | Core simulation loop timing and asset integrity layer |

- Core entrypoint: `core/reaper_ecosystem_core.rpr`
- Machine manifest: `core/ecosystem_core.v1.json`
- C17 Core API: `include/reaper/ecosystem_core.h`, `src/ecosystem_core.c`
