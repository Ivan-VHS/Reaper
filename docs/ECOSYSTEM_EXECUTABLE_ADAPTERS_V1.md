# Reaper executable ecosystem adapters v1

**Status:** first checked-in adapter tranche; not a full source-language rewrite  
**Canonical language:** Reaper (.rpr, canonical flow operator ::)  
**Inventory snapshot:** 11 December 2026  
**Machine-readable inventory:** ecosystem/catalog.v1.json

## Purpose

This change establishes a single Reaper-facing contract layer for the nine repositories visible to the connected Ivan-VHS GitHub account at the inventory snapshot. It adds ten executable Reaper modules and a deterministic smoke program, a Python catalog/verification command, and a small C17 inventory-path helper with native regression coverage.

The modules are intended to run under the existing Reaper reference interpreter. They are not a source-to-source transpilation of every foreign-language file. In particular, they do not pretend that validating a request is the same thing as invoking a DAK kernel service, OPlague device operation, VentuSample renderer, SAM cognitive engine, or any other project-specific native executable.

## Repository coverage

The inventory records 8,960 Git tree files and 1,098 existing .rpr files across nine repositories. Counts are Git tree blob counts for the main branches and are not a count of independently executable features.

| Repository | Reaper adapter | Current scope |
|---|---|---|
| Reaper | ecosystem/reaper/compiler.rpr | Target, backend, optimization and artifact-evidence contracts |
| Pytyliki | ecosystem/pytyliki/native.rpr | Fixed-width integers, bounded numeric vectors, memory budget and target descriptors |
| DAK | ecosystem/dak/system.rpr | Capability-set admission, bounded system requests and aligned memory-region checks |
| OPlague | ecosystem/oplague/inspection.rpr | Read-only metric and device-snapshot validation |
| VentuSample | ecosystem/ventusample/audio.rpr | Offline render request, audio route and buffer-size contracts |
| Kaskad | ecosystem/kaskad/math.rpr | Exact integer rational normalization, addition and multiplication |
| Ynifed | ecosystem/ynifed/repository.rpr | Repository nodes/edges and decision-record validation |
| MEMENTO | ecosystem/memento/rift.rpr | RIFT record, lifecycle and workspace snapshot contracts |
| SAM | ecosystem/sam/neuro.rpr | Bounded neural-event and memory-record validation, weighted scoring |
| Shared core | ecosystem/core/result.rpr | Common success/error result envelope |

ecosystem/smoke.rpr imports all ten modules and exercises positive, negative and boundary cases. Run python -m reaper ecosystem verify to parse every catalogued .rpr module without executing it. Run python -m reaper ecosystem smoke to execute the pure Reaper conformance program in the reference runtime.

## Source ownership and safety

- Reaper owns canonical grammar, compiler orchestration, shared result contracts and adapter validation.
- Pytyliki remains the owner of its low-level native mechanisms and target-specific primitives.
- DAK remains the owner of the OS, kernel, privileged services, storage and device lifecycle. Adapter contracts cannot mint host capabilities.
- OPlague inspection contracts are read-only. A valid snapshot is not a security verdict or proof of device access.
- VentuSample retains its audio DSP and offline rendering ownership. This tranche does not create a real-time callback, DAW engine or implicit audio-device access.
- Kaskad's rational helpers use exact integer operations for the bounded represented values. They do not establish a proof assistant or validate all K3 research artifacts.
- Ynifed and MEMENTO retain their own repository and RIFT storage implementations. These Reaper modules define only validated data shapes and transitions.
- SAM's adapter validates event/memory records and computes a bounded weighted score. It does not claim to reproduce or replace the native or Python neural/cognitive engines.
- Native library loading, process spawning, network I/O, filesystem mutation, hardware I/O and privileged OS operations remain opt-in host effects with existing runtime/ABI checks.

Foreign C, C++, Rust, Go, Python, Swift, Lua, shell and other implementations are not mechanically renamed to .rpr. They remain authoritative until a behavior-preserving Reaper implementation passes domain-specific conformance, numerical, ABI, licensing and security review. The catalog deliberately labels the adapters as contract-only where that bar has not been met.

## Verification

From the repository root:

~~~sh
python -m reaper ecosystem list
python -m reaper ecosystem verify
python -m reaper ecosystem smoke
python -m unittest tests.test_ecosystem -v
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

The standalone C17 index helper is compiled with the repository's warning profile and has positive and negative tests for relative paths, Git blob identifiers and filename extensions. It does not download repository content or authenticate a Git object; it validates metadata already supplied by a trusted caller.

## Promotion gates

A domain adapter may be promoted from contract-only to partial or implemented only when its source owner, versioned contract, executable operation, effect/capability policy, resource limits, failure semantics, regression/conformance tests, target ABI and reproducible build evidence are all present. Parsing a module or passing a request validator alone is never sufficient evidence of a working backend.
