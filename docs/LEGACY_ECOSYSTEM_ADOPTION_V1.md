# Legacy ecosystem adoption — Reaper

This page maps historical Reaper-side work from earlier project planning into the current language and toolchain repository. It is a lineage and source-of-truth map, not a claim that every proposed compiler feature is complete.

## ReaperCripple becomes one Reaper

The older **ReaperCripple** label described the host-tested core and developer-tooling line. It is not a second current product, compiler or runtime. Its useful work belongs in the existing Reaper frontend, semantic layer, Python reference runtime, native C17 track, IDE, LSP/DAP, diagnostics and conformance suite.

The canonical language remains **Reaper**, with `::` as the flow-composition operator. Do not restore old spellings, duplicate parser implementations or create a parallel runtime because of the historical project name.

## R7–R14 compiler and IDE work

The earlier R7–R14 roadmap called for stable diagnostics, source locations, actionable suggestions, LSP integration and quick fixes. Current code already provides several of these foundations:

- `reaper/diagnostic_catalog.py` — stable diagnostic definitions and actionable help, including `RPR-E0013`.
- `reaper/diagnostics.py` — maps lexer/parser/runtime failures into stable diagnostic codes.
- `reaper/language_service.py` — publishes source-ranged diagnostics and localized help data.
- `docs/errors/DIAGNOSTICS.md` — diagnostic registry and operator-facing explanation.
- `tests/test_diagnostics.py` and `tests/test_language_service.py` — regression coverage for the diagnostic contract.

Continue from these canonical modules. For each remaining R7–R14 item, record its exact source path, acceptance tests and maturity. Do not create a new quick-fix or LSP registry if the current service already owns the same data.

## Compiler completeness and native backend

The historical "full compiler" ambition is reconciled with the current semantic-core, typed-IR, C17 lowering and conformance architecture. A feature proposal atlas is an inventory, not implementation evidence. The Python reference runtime, native C17 subset and future backends retain separate maturity states. No compiler is described as complete until grammar, semantic, IR, runtime and backend conformance gates pass for the supported language slice.

Relevant current source-of-truth pages:
- [Semantic core](REAPER_SEMANTIC_CORE_V1.md)
- [Engineering 48-point roadmap](ENGINEERING_48_ROADMAP.md)
- [Feature proposal atlas](REAPER_FEATURE_PROPOSAL_ATLAS_STAGE_0_2.md)
- [Diagnostics](errors/DIAGNOSTICS.md)
- [Conformance corpus](../conformance/README.md)

## Elbrus E2K

The historical E2K work becomes an optional target profile, not a replacement for the current x86_64 baseline. The repository already contains `cmake/toolchains/elbrus-e2k.cmake` and `docs/ELBRUS_E2K.md`. VLIW scheduling, vectorization, cache alignment, fixed-point arithmetic, zero-copy DMA, CPU pinning and LTO must be tied to a real toolchain and target-hardware evidence. A CMake toolchain file alone does not prove E2K code generation or runtime support.

## Cross-repository boundaries

- DAK owns the OS kernel, DABI64 runtime loading, privileged services and native OS integration.
- Pytyliki owns C11 host diagnostics and bounded processor measurement.
- OPlague owns read-only device/driver/package evidence and its explicitly gated driver-apply path.
- VentuSample owns all audio, DSP, sample and plugin implementation. Reaper may define language or metadata contracts but does not own duplicate audio modules.
- SAM owns merge policy and queue decisions; Reaper policy contracts may be consumed by SAM but must not become a second merge authority.

The machine-readable crosswalk is [`../ecosystem/legacy-work-adoption.v1.json`](../ecosystem/legacy-work-adoption.v1.json).
