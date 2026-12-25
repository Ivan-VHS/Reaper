# Ivan-VHS Four-Language Federation v1

**Status:** normative ownership and interchange baseline; staged implementation, not a claim of four complete compilers.  
**Coordinator:** REAPER.  
**Projects:** REAPER, VentuSample, Pytyliki and OPlague/OPLAG.

## 1. Architectural decision

The four languages form a federation, not a language merger. Each keeps its own syntax, parser, semantic model, runtime, domain-specific IR and release cycle. Shared contracts connect them at explicit boundaries. No project is required to parse another project's source.

| Language | Owns | Primary source | Executable boundary |
|---|---|---|---|
| REAPER | General-purpose systems logic, typed analysis, application policy and orchestration | `.rpr` | Reaper VM; bounded, experimental C17 AOT |
| VENTU | Audio projects, typed audio graphs, DSP-domain meaning and offline rendering | `.vnt` (frontend still specified) | Existing C++20 renderer and C11 DSP modules |
| PYTYLIKI | Native systems mechanisms, fixed-width ABI, CPU/SIMD/memory/target primitives | C11 APIs; partial Iron/PFL/System Array surfaces | C11 libraries and reviewed native contracts |
| OPLAG | Declarative platform configuration, driver-package and DLL metadata contracts | `.oplag` | Static manifest compiler; no payload execution |

OPlague is the existing inspection workbench. OPLAG is its declarative language. They are related but not interchangeable names or maturity claims.

## 2. Ownership rules

1. REAPER owns general application logic and cross-domain orchestration. It does not become the owner of audio DSP, hardware primitives or driver payloads.
2. VENTU owns audio-domain algorithms, audio graph semantics, render scheduling and its migrated C/C++ DSP modules.
3. PYTYLIKI owns generic native mechanisms: fixed-width types, memory, SIMD, CPU and hardware-facing primitives. A primitive can be reused by VENTU only through an explicit ABI and deadline/memory evidence.
4. OPLAG owns the declaration and validation of platform manifests. OPlague owns static device/package inspection and evidence. Neither one installs drivers or loads DLLs.
5. Every source module has exactly one canonical owner. No duplicated source ownership, silent code relocation or implicit cross-project build dependency.

## 3. Shared contracts by compiler layer

The federation standardizes exchange envelopes—not internal compiler representations.

| Layer | Shared contract | Required invariant |
|---|---|---|
| Source identity | source id, language id/version, normalized relative path, UTF-8 content digest | Source identity is stable and content-addressed |
| Source maps | UTF-8 byte offsets, half-open ranges, explicit generated/original relation | Never guess spans or silently reinterpret codepoint offsets |
| Diagnostics | stable code, severity, message, primary span, related spans, producer | A diagnostic keeps its originating language and source |
| Types | canonical primitive names, widths, signedness, units, layouts and nullability where relevant | No implicit lossy conversion |
| Effects/capabilities | declared effects, requested capabilities, host grant and bounded resources | Declaration is not authorization |
| Modules/dependencies | stable module id, version constraint, exact resolved digest, dependency edge | No floating dependency in a reproducible build |
| IR | language-owned AST/IR plus versioned adapters | No universal AST forced on all four languages |
| Artifacts | media type, target triple, ABI, size, SHA-256, provenance and source-map digest | Consumers recompute digests and validate target/ABI |
| Build graph | immutable inputs, explicit actions, dependency edges, limits and deterministic outputs | No shell-string execution or ambient tool discovery |
| IDE/debug | source-map identity, diagnostic codes, symbol/IR identity, execution backend | IDEs display facts from the compiler, not duplicated parsers |
| Conformance | positive, negative, malformed-input, boundary and determinism fixtures | A feature is advertised only for passing implementations |

New source spans use `utf8-byte-half-open`. Existing Reaper IR v1 uses legacy codepoint spans and must remain explicitly marked until a versioned successor and adapters exist. Never mutate the meaning of `reaper.ir.v1` in place.

## 4. Language-level implementation profile

### REAPER

The normative Semantic Core and grammar define the supported `.rpr` slice. Lexer/parser, CLI and bytecode VM are implemented; conservative type analysis, IDE/DAP semantics and C17 AOT are partial. The current basic-block IR is structural and is not yet the single AST → typed IR → VM/native pipeline. Keep its current boundaries visible.

### VENTU

The typed audio graph, Sonic vocabulary and offline-rendering contracts are specified around an existing C++20 renderer/C11 DSP base. The `.vnt` language frontend is not yet a complete lexer/parser/type-checker/compiler. Sonic descriptors are descriptive metadata; they are not hidden DSP commands. Audio graph cycles require declared delay; rendering remains offline and bounded until a separately evidenced real-time contract exists.

### PYTYLIKI

The C11 native core and C ABI v1 are implemented. Iron Syntax has a bounded parser/AST/checker slice; System Array is a normalization surface; PFL has a native typed dependency-graph API but no textual `.pfl` frontend. The future native language toolchain requires typed hardware IR, ownership/regions, address spaces, effects, target constraints and conformance evidence. Do not label that roadmap as shipped.

### OPLAG / OPlague

OPLAG starts with a keyboard-first, line-oriented `.oplag` source format and a static manifest compiler. It describes configuration resources, INF/SYS/CAT/UDRV packages, native libraries, requirements and deny-by-default policy. The initial frontend validates declarations and emits deterministic JSON; it does not parse arbitrary configuration semantics, inspect PE exports, verify Authenticode, install a driver or load a DLL. Those operations remain in bounded OPlague inspectors or explicit future adapters.

## 5. Interoperability graph and maturity

The machine-readable graph is `federation/language-federation.v1.json`. Each edge names its direction, exact contract, transport and maturity. The meanings are:

- `implemented`: producer and consumer exist with tests/evidence;
- `partial`: a real producer/consumer slice exists, but end-to-end coverage is incomplete;
- `specified_only`: a schema or design exists without a complete executable consumer path;
- `planned`: no implementation is claimed;
- `not_applicable`: direct coupling is intentionally absent;
- `bootstrap`: an initial implementation exists but is not a complete integration.

A source pin, JSON schema, catalog entry, PR or passing producer test does not by itself upgrade an edge to `implemented`.

## 6. Build and execution model

A future federation build is a dependency-first DAG:

`resolve -> validate-source -> frontend -> semantic-check -> lower -> backend -> verify-artifact -> package -> report`

Only the stages required by the selected language are present in a particular graph. Reaper source is not evaluated as Ventu audio; Pytyliki native calls are not performed by a JSON validator; OPLAG builds metadata, not drivers. Each node records tool identity/version, exact input digests, target, outputs, limits and diagnostics.

Execution policy remains domain-specific:
- REAPER: explicit VM/native backend selection, bounded runtime effects, explicit FFI path.
- VENTU: offline render by default, deterministic seed/parameters, preallocated bounded DSP; no foreign calls from audio callbacks without separate RT proof.
- PYTYLIKI: synchronous fixed-width ABI v1 and caller-owned buffers; hardware effects require explicit host capabilities.
- OPLAG/OPlague: read-only static validation; no install, load, extract, execute or network access.

## 7. DSP ownership resolution

The existing migration notes contain two competing statements about DSP source ownership. This federation resolves the boundary as follows: VENTU owns domain DSP algorithms and already migrated audio modules; PYTYLIKI owns reusable generic CPU/SIMD/memory/hardware primitives. Reuse is through a declared C ABI with target, ownership, alignment, determinism and real-time evidence. A module is never simultaneously owned by both repositories.

## 8. CI, IDE and release gates

A release may claim a federation feature only when:
1. the producer schema and consumer schema are versioned;
2. positive, negative, malformed-input and resource-boundary fixtures pass;
3. source maps and diagnostics preserve their origin;
4. ABI version, structure size, calling convention, ownership and lifetime are verified;
5. toolchain, target, dependency closure and artifact digests are pinned;
6. no forbidden side effect is reachable in the default profile;
7. IDE/CLI maturity is reported separately from compiler maturity;
8. the affected peer repositories have evidence for the changed edge.

The local profile schema is mirrored into each repository for offline validation. The canonical schema is maintained in REAPER. Mirrors must be byte-identical for a given contract release.

## 9. Initial delivery scope

This change introduces the federation registry, machine-readable local profiles and common JSON Schema, plus a working OPLAG frontend for the first declarative subset. It does not pretend that the full VENTU or PYTYLIKI source compilers, a universal typed IR, a common package manager or a single debugger are already complete.

The next implementation gates are: canonical source/diagnostic envelope adapters; typed IR successor and verifier; deterministic dependency resolver; Ventu `.vnt` parser; Pytyliki `.pfl` frontend and hardware IR; OPLAG config/PE/ABI static adapters; shared conformance runner; IDE/LSP adapters.

## 10. Verification

From this repository:

```sh
python -m unittest tests.test_language_federation -v
python -m reaper --check federation/ivan-vhs-six-repo.v1.rpr
```

The first command validates the four-project registry and deny-by-default invariants. The second remains the existing six-repository federation check; it is not replaced by this four-language profile.
