# Reaper executable examples

These examples are small, runnable language programs. Each source file starts with its purpose, invocation and expected success marker. They are arranged by the language feature they exercise rather than by implementation subsystem.

## Starter path

| Example | What it demonstrates | Run |
|---|---|---|
| [01-basics/control_flow.rpr](01-basics/control_flow.rpr) | UTF-8 text, immutable and mutable bindings, functions, ranges, loops and branching | `python -m reaper examples/01-basics/control_flow.rpr` |
| [02-collections/functional_pipeline.rpr](02-collections/functional_pipeline.rpr) | Lists, higher-order functions, flow composition and reduction | `python -m reaper examples/02-collections/functional_pipeline.rpr` |
| [03-text/text_processing.rpr](03-text/text_processing.rpr) | Trimming, Unicode-aware case conversion, replacement and predicates | `python -m reaper examples/03-text/text_processing.rpr` |
| [04-resources/read_fixture.rpr](04-resources/read_fixture.rpr) | UTF-8 file reading and deterministic resource closure with `with_file` | `python -m reaper examples/04-resources/read_fixture.rpr` |
| [hollow_flow.rpr](hollow_flow.rpr) | Option and Result pipelines, short-circuiting, recovery and cleanup | `python -m reaper examples/hollow_flow.rpr` |
| [modules/main.rpr](modules/main.rpr) | Import aliases, exported functions and exported values | `python -m reaper examples/modules/main.rpr` |
| [graphics_minimums_smoke.rpr](graphics_minimums_smoke.rpr) | Compose portable visual atoms into a renderer-neutral scene packet | `python -m reaper examples/graphics_minimums_smoke.rpr` |
| [system_graphics_minimums_smoke.rpr](system_graphics_minimums_smoke.rpr) | Build a complete semantic desktop window from system widgets | `python -m reaper examples/system_graphics_minimums_smoke.rpr` |

## Advanced line-concept examples

| Example | What it demonstrates | Run |
|---|---|---|
| [advanced/failure_policy.rpr](advanced/failure_policy.rpr) | Typed failure records, retryability and bounded retry policy | `python -m reaper examples/advanced/failure_policy.rpr` |
| [advanced/error_envelope.rpr](advanced/error_envelope.rpr) | Versioned error envelope, immutable context enrichment and rendering | `python -m reaper examples/advanced/error_envelope.rpr` |
| [advanced/hollow_concept.rpr](advanced/hollow_concept.rpr) | Hollow state construction, bounded transitions and return to zero | `python -m reaper examples/advanced/hollow_concept.rpr` |
| [advanced/scene_navigation.rpr](advanced/scene_navigation.rpr) | Validated scene graph, cursor navigation and bounded history | `python -m reaper examples/advanced/scene_navigation.rpr` |
| [advanced/calculation_flow.rpr](advanced/calculation_flow.rpr) | Checked calculation, canonical pipeline composition and trace | `python -m reaper examples/advanced/calculation_flow.rpr` |

The design rationale and per-line mapping live in [Five line concepts expansion v1](../docs/LINE_CONCEPTS_EXPANSION_V1_RU.md).

## 30-example concept gallery

The independent concept gallery contains 30 runnable programs across Failure Flow, Error Envelope, Hollow Concept, Scene Flow and Calculation Flow. It includes retry decisions, structured error context, state transitions, scene branches, calculation traces and invalid-input guards.

- [Gallery catalogue](../docs/CONCEPT_GALLERY_30_V1_RU.md)
- Run the full gallery: `python -m unittest tests.test_concept_gallery -v`

## Ukrainian-language profile

| [ka/hello.ka](ka/hello.ka) | Українські ключові слова KA, автоматичну локаль `uk`, функції та виконання через спільний runtime Reaper | `python -m reaper examples/ka/hello.ka` |

## Advanced line-concept examples

| Example | What it demonstrates | Run |
|---|---|---|
| [advanced/failure_policy.rpr](advanced/failure_policy.rpr) | Typed failure records, retryability and bounded retry policy | `python -m reaper examples/advanced/failure_policy.rpr` |
| [advanced/error_envelope.rpr](advanced/error_envelope.rpr) | Versioned error envelope, immutable context enrichment and rendering | `python -m reaper examples/advanced/error_envelope.rpr` |
| [advanced/hollow_concept.rpr](advanced/hollow_concept.rpr) | Hollow state construction, bounded transitions and return to zero | `python -m reaper examples/advanced/hollow_concept.rpr` |
| [advanced/scene_navigation.rpr](advanced/scene_navigation.rpr) | Validated scene graph, cursor navigation and bounded history | `python -m reaper examples/advanced/scene_navigation.rpr` |
| [advanced/calculation_flow.rpr](advanced/calculation_flow.rpr) | Checked calculation, canonical pipeline composition and trace | `python -m reaper examples/advanced/calculation_flow.rpr` |

The design rationale and per-line mapping live in [Five line concepts expansion v1](../docs/LINE_CONCEPTS_EXPANSION_V1_RU.md).

## 30-example concept gallery

The independent concept gallery contains 30 runnable programs across Failure Flow, Error Envelope, Hollow Concept, Scene Flow and Calculation Flow. It includes retry decisions, structured error context, state transitions, scene branches, calculation traces and invalid-input guards.

- [Gallery catalogue](../docs/CONCEPT_GALLERY_30_V1_RU.md)
- Run the full gallery: `python -m unittest tests.test_concept_gallery -v`

## Existing focused examples

The root of this directory also contains focused programs for the flow operator, mathematical invariants, orthogonal metrics, typed registries, neural-system contracts, native scalar lowering, platform evidence and the read-only device audit. Their CI coverage is kept explicit in [the Reaper workflow](../.github/workflows/ci.yml).

## Running and checking

From the repository root:

```sh
python -m reaper --check examples/01-basics/control_flow.rpr
python -m reaper examples/01-basics/control_flow.rpr
python -m unittest discover -s tests -v
```

The reference runtime enforces execution-step, collection, text, heap and open-resource limits. Examples use the checked language/runtime surface; they do not imply that a reserved token or a planned native feature is executable.

## Capability boundaries

The current reference language has functions, branching, loops, lists, text helpers, modules, managed text files, heap/region primitives and opt-in native FFI. The project does not expose a general command-line argument API, regular-expression engine, TCP/UDP/HTTP client/server API or general-purpose async/thread API through the language built-ins today. Those domains are deliberately not represented by pretend examples. Native C17 parity is also partial; use the documented reference runtime for the executable `.rpr` examples.
