# Reaper GitHub Fleet Control v1

**Status:** initial implementation / repository snapshot  
**Snapshot:** 2026-12-25  
**Control repository:** [Ivan-VHS/Reaper](https://github.com/Ivan-VHS/Reaper)

## Purpose

Reaper is the canonical control language and coordination layer for the connected Ivan-VHS GitHub fleet. Repository policy, cross-project contracts, module inventories, integration plans and new improvement logic are authored in **Reaper source (`.rpr`)** and maintained here.

This is a control-plane consolidation, not a destructive source merger. Native code remains with the project that owns its ABI, runtime, security boundary, licence and build chain. Reaper owns the readable contract and orchestration decision; a peer adapter performs real work only when an explicit, tested host integration exists.

## Inventory boundary

The connected GitHub integration exposes nine repositories on their `main` branches:

| Repository | Native authority |
|---|---|
| Reaper | Canonical language, reference runtime, compiler and orchestration |
| Pytyliki | C11 processor/ABI and bounded hardware tools; Python workbench |
| OPlague | OPL v1 bounded inspection plans; Python host; Rust 2024/Slint desktop |
| VentuSample | C++ audio/sample runtime and C11 DSP compatibility |
| DAK | DAK OS C11/DABI64; C++17/Qt host desktop; Python host services |
| Kaskad | Python exact finite K3 reference and C11 research tools |
| SAM | Polyglot merge policy, queue adapters and explicit GitHub/Bash action boundary |
| Kungen | Markdown curriculum and Python publishing tools; no DSL/runtime is claimed |
| Potreby | Active C++20 fighting game, optional C ABI module; Reaper game path is prototype-only |

Immutable branch heads are recorded in `ecosystem/github_fleet.v1.json`. This is a connected-account inventory, not a claim that it enumerates every private or inaccessible GitHub repository. The older `ecosystem/catalog.v1.json` is a 2026-12-11 snapshot. `ecosystem/repository_federation.v3.json` is retained as a separate 774-system compatibility matrix; its historical membership includes Ynifed/MEMENTO and omits Potreby. Do not use either legacy file as the current connected-account roster. A federation v4 migration needs live peer adapters and fixtures first.

## Language federation

The machine-readable portfolio includes Reaper `.rpr`, the KA profile, Python, C11/C17, C++, Rust, TypeScript, Go, Bash, PHP, Lua, Erlang, SQL, C#, Kotlin, Swift, Haskell, Zig, OPL v1, Kremniy/PTL, Markdown, Slint, HTML/CSS/JavaScript and Malbolge (archival only). JSON, YAML and TOML are tracked as metadata/build formats rather than separate programming-language runtimes.

A language entry does not mean Reaper can compile, link or execute it. Native tests, ABI and build chains remain authoritative until an adapter passes the promotion gates.

## Framework consolidation

The public selector remains exactly six Jora families:

1. Kapsul
2. ESTROMO
3. PZERO
4. Odin-Odin
5. HWGX
6. Zozo

Their public source of truth is `frameworks/jora_final_six.rpr`. No legacy folder, framework proposal or internal module is silently promoted into a seventh public selector.

The registry also preserves non-public inventories: the 11-module family exported from `frameworks/family.rpr`, Next10, DOM foundational modules, 18 retained standalone modules, 20 metadata-only federation namespaces, 14 language/runtime subsystems and 19 integration surfaces. These are parallel/overlapping inventories and must not be added into a public framework count.

Each peer repository exposes `frameworks/native_ui_scene_v1.rpr`; Pytyliki also has `frameworks/scale3`. Those modules stay locally owned and must be tested in their source repositories.

## Reaper peer adapters

Existing adapters are preserved for Pytyliki, OPlague, VentuSample, DAK, Kaskad, SAM and Kungen. This change adds `ecosystem/potreby.rpr` for Potreby.

Potreby's adapter is deliberately **contract-only**. It records the C++20 product runtime, C ABI boundary, match/replay contract surfaces and DAK launch boundary. It does not turn the technical Reaper fighting prototype into the active game runtime.

## Module ownership and effects

| Domain | Owner | Reaper's role |
|---|---|---|
| Language/compiler core | Reaper | Canonical syntax, semantics, IR and compile/build policy |
| Processor/ABI | Pytyliki | Typed request, bounds and ABI compatibility contract |
| Device/driver inspection | OPlague | Read-only evidence and bounded inspection policy |
| Audio generation/DSP | VentuSample | Session, timebase, pack and offline-render contracts |
| OS/kernel/desktop | DAK | Capability and service policy; privileged execution remains native |
| Exact mathematical research | Kaskad | Typed experiment and evidence records; no proof-by-metadata |
| Repository automation | SAM | Eligibility policy and queue plan; GitHub writes remain explicit adapter actions |
| Curriculum/publication | Kungen | Content, provenance, practice and safeguarding contracts |
| Fighting game | Potreby | Product/build/replay/ABI contracts; C++20 owns gameplay |

Audio modules stay in VentuSample. DAK kernel and privileged services remain behind DAK's native capability gates. OPL stays bounded and read-only. GitHub network writes are not performed by a Reaper source file merely because it can describe a plan.

## Promotion gates

A contract or adapter moves from `contract-only` or `partial` toward `implemented` only with:

1. Verified source ownership and licence provenance.
2. A versioned typed contract and stable diagnostic/error behavior.
3. Explicit effects and narrow host-capability admission.
4. Resource bounds, timeout and cancellation behavior.
5. Positive, negative, boundary and regression tests in the owning project.
6. ABI and numerical conformance for the real target.
7. Reproducible build evidence and independent review.

Missing or ambiguous peer evidence fails closed. A parser pass, hash, generated manifest or wrapper test is not proof that a foreign engine has been executed.

## Future improvement rule

For future relevant project improvements:

1. Author the control logic and cross-project contract in Reaper `.rpr`.
2. Add a versioned JSON schema/manifest when another repository consumes the contract.
3. Add positive, negative, boundary and regression fixtures in Reaper and the owning peer project.
4. Keep native implementation changes in the native owner repository and add an explicit Reaper adapter.
5. Update the fleet registry and CI when a repository, language surface, framework or module changes.
6. Report exact implementation status; use `implemented` only after the current run verifies behavior.

## Validation

From the Reaper repository root:

```sh
python -m pip install -e .
python -m reaper --check ecosystem/github_fleet.v1.rpr
python -m reaper --check ecosystem/potreby.rpr
python -m reaper ecosystem/github_fleet.v1.rpr
python -m unittest tests.ecosystem.test_github_fleet -v
```

The GitHub Actions workflow `.github/workflows/github-fleet-control.yml` runs the static and manifest checks. Cross-repository execution and native parity remain separate evidence gates.
