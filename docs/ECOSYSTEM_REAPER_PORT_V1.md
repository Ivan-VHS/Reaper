# Reaper Ecosystem Port v1

**Status:** phase-one executable domain contracts and inventory; not a completed file-by-file transpilation.  
**Snapshot:** 11 December 2026.  
**Canonical source:** `.rpr`.  
**Canonical language/runtime owner:** Reaper.

## Scope

The first connected-account inventory contains nine repositories and 8,960 tracked file entries, of which 1,098 already use the `.rpr` extension. The inventory is recorded in `reaper_ecosystem/portfolio_v1.rpr` and checked by `examples/ecosystem_portfolio_smoke.rpr`.

The phase-one contracts are added in each domain repository under `reaper_ecosystem/domain_contract_v1.rpr`, with executable smoke programs in `reaper_ecosystem/domain_contract_smoke_v1.rpr`. They provide executable, bounded Reaper policy for the owning domain; they do not replace native implementations or assert that every source file has been translated.

The source inventory in `reaper_ecosystem/source_inventory.v1.json` classifies 4,134 recognized source files across the nine repositories: 1,098 are already `.rpr`, and 3,036 remain in other implementation languages. The inventory records extension counts per repository; it is an inventory, not proof of successful porting.

## Ownership and backend rules

- Reaper owns canonical syntax, semantic analysis, typed contracts, portable IR and reference-runtime behavior.
- DAK owns kernel, boot, process, memory, device and privileged host effects.
- Pytyliki owns bounded native mechanisms, processor measurements and target ABI evidence.
- VentuSample owns offline DSP/audio-domain processing and its native render implementation.
- OPlague owns read-only security/device evidence and its inspection runtime.
- Kaskad owns exact mathematical models and research provenance.
- Ynifed owns repository graph and decision/archive semantics.
- MEMENTO owns RIFT records, workspace lifecycle and durable local storage.
- SAM owns merge-queue orchestration and its cross-language workers.

C, C++, assembly, Rust, Go, Swift, Java-family and other owner runtimes remain native boundaries where ABI, hardware access, real-time constraints, licensing or runtime semantics require it. Reaper adapters must be versioned, typed, bounded and explicit about effects. A Reaper policy module is not permission to perform privileged host actions.

## Verification

The central file inventory is tested by `tests/test_ecosystem_portfolio.py`, which reconciles the repository totals and per-language counts with the executable portfolio. 
Run the central contract with:

```sh
python -m reaper examples/ecosystem_portfolio_smoke.rpr
```

The Reaper CI test also executes this source with the reference runtime. It checks repository identity uniqueness, inventory shape, file totals and the native-boundary policy.

## Completion definition

A project is considered migrated only when each selected domain unit has: a Reaper source module; a passing reference-runtime test; a versioned adapter for remaining host/native effects; compatibility fixtures against the owner implementation; and an explicit status backed by CI evidence. File counts and a generated manifest alone do not satisfy this definition.
