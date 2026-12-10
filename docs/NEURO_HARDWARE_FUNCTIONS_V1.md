# Reaper Neuro Hardware Functions v1

**Canonical source:** `stdlib/neuro_hardware.rpr`  
**Conformance fixture:** `examples/neuro_hardware.rpr`  
**Owner:** DAK / Reaper  
**Maturity:** deterministic reference-runtime functions; no privileged hardware control or distributed compute provider is included.

## Purpose

This package expresses the requested processor, thermal, board-load, peripheral-budget, compatibility, debugging and aggregation ideas as bounded Reaper functions. The functions accept caller-provided measurements and descriptors. They do not collect telemetry, write registers, change clocks or voltages, control fans, run DMA, access firmware, contact cloud services or reverse the execution of a physical CPU.

The package can call the existing `neural_systems.rpr` inference function through `neural_score(model, features)`. The caller must supply a model that passes the existing neural-system validator; no trained weights or claimed prediction quality are fabricated by this package.

## Function catalogue

| Requested concept | Reaper function | Executable behavior | Boundary |
|---|---|---|---|
| Обратный ход процессора | `debugger_step` | Step backward/forward across a bounded recorded trace | Replays saved snapshots; cannot reverse CPU instructions or external side effects |
| Холодный вычет разниц | `cold_difference` | Baseline subtraction with a configurable deadband | Arithmetic over supplied measurements |
| Облачный обсчёт степеней | `cloud_power_plan` | Computes bounded integer powers and returns a work/offload-eligibility plan | No socket, remote execution or data transfer; explicit opt-in still does not execute remotely |
| Охлаждение процессора медью | `copper_thermal_estimate` | Estimates conduction-path thermal resistance and temperature rise using (R_{th}=L/(kA)) | Model only; actual heatsink, airflow, contact resistance and sensors are external |
| Анализ нагрузки текстолита | `pcb_load_assess` | Estimates (I^2R) trace heating and compares current with a supplied rating | Requires board geometry, material, temperature and design limits from a qualified source |
| Суммирование мощностей периферии | `peripheral_power_sum` | Adds device loads on one declared supply rail and reports headroom | No cross-rail power pooling or electrical current injection |
| Буст вне ловушки | `boost_headroom` | Produces a 0..1 recommendation from thermal, power and scheduler headroom | Recommendation only; no clock, voltage, fan or TDP changes |
| Равенство железа | `hardware_equivalence` | Compares required and available feature identifiers | A match means declared feature-set compatibility, not identical silicon |
| Равенство систем | `system_equivalence` | Compares ABI major, ISA, pointer width, endianness and calling convention | Contract compatibility only |
| Системный отладчик | `debugger_step` | Provides bounded snapshot navigation | Not a kernel debugger, breakpoint engine or live register reader |
| Сумматор функций | `function_sum` | Calculates a bounded weighted aggregate with compensation | Deterministic scalar arithmetic |
| Сумматор монополий | `monopoly_sum` | Computes provider concentration using HHI (0–10,000) | Descriptive concentration metric, not a legal competition finding |

## Numeric and work limits

- Scalar magnitude: at most 1,000,000.
- Hardware feature lists: at most 128 entries.
- Peripheral list: 1–32 loads, interpreted as one rail only.
- Debug trace: at most 256 recorded frames.
- Integer exponent: 0–64 with a caller-supplied result limit.
- Provider shares: 0–1 and total share 1.0 ± 0.001.
- The functions reject malformed inputs and calculations outside their numeric bounds.

## Electrical safety decision

The suggested idea of increasing the GPU PCIe bus through RAM thyristors is not implemented. RAM and GPU power rails are not interchangeable power reservoirs, and a software policy cannot safely route current between them. A PCIe power budget must be assessed against the motherboard, slot, auxiliary connectors and PSU rail specifications; protection, current limits and thermal design remain hardware responsibilities. The DAK function only sums loads within one explicitly identified rail and reports headroom.

## Verification

Run the maintained Reaper reference-runtime checks:

```sh
python -m reaper --check examples/neuro_hardware.rpr
python -m reaper examples/neuro_hardware.rpr
```

Expected marker: `REAPER_NEURO_HARDWARE_V1:PASS`. The conformance fixture is also included in `scripts/verify-all.sh` and the Reaper GitHub Actions workflow.

## Native parity

This file is the canonical Reaper reference implementation. It does not claim AOT/native parity for list operations. DAK's separate C17 library mirrors the bounded arithmetic and trace primitives behind a native ABI and has its own CTest suite.
