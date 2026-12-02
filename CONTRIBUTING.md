# Contributing to Reaper

Reaper is a flow-first language with a Python compatibility reference runtime and a separately evolving native C17 track. Keep syntax, semantics, diagnostics, runtime limits and language-service contracts aligned.

## Before opening a pull request

1. File a focused issue with a minimal `.rpr` example and the exact command or editor action.
2. Treat source files as untrusted input. Preserve parser, instruction, collection, text, heap and open-resource limits.
3. Do not describe a reserved token or roadmap entry as executable until parsing, runtime behaviour and tests all exist.
4. Keep diagnostic codes stable. Add a new code instead of repurposing an old one, and update `docs/errors/DIAGNOSTICS.md`.
5. Keep FFI disabled unless a user explicitly opts in.
6. Apply [Ivan-VHS Code Style](docs/IVAN_VHS_CODE_STYLE.md), the [Reaper Psychoporter 666 Code](docs/PSYCHOPORTER_666.md) and the shared [Psychoporter profile](https://github.com/Ivan-VHS/DuckOS/blob/main/docs/PSYCHOPORTER_CODE_STYLE.md). Preserve actual Reaper syntax, C/C++ idioms and the owning subsystem's formatter.
7. Cite only Constitution rules that materially apply to the change. CURRENT, TARGET and HOST requirements must remain distinct.

## Local verification

~~~sh
python -m unittest discover -s tests -v
python -m reaper --check examples/flow.rpr
git diff --check
~~~

When native components change, also configure and run the repository's CMake/CTest targets. If NOO TAH changes, run its Node.js compatibility workflow/tests as documented.

## Pull request expectations

Explain grammar and compatibility impact, resource bounds, diagnostics, runtime behavior and test coverage. Include a short .rpr example for syntax changes. Do not promote partial native C17 behavior to full language support.

## Psychoporter 666 review gate

Use [Psychoporter 666](docs/PSYCHOPORTER_666.md) as Reaper's normative code-style and engineering doctrine.

For each change:
1. Select only the rules that apply to the changed language layer, target and risk.
2. Check current grammar and feature maturity before using proposed syntax or claiming compiler support.
3. Review naming, data contracts, source spans, resource bounds, effects/capabilities, failure paths and tests.
4. Keep the PR focused; record justified exceptions and compatibility impact.
5. Run python tools/validate_psychoporter.py to verify the constitution/profile structure.

The validator checks document integrity only. A passing result does not certify implementation quality or replace code review, unit/integration tests, native parity checks or hardware qualification. Do not force every rule onto every module.

When principles conflict, use this order: correctness and safety → public contract and compatibility → clarity → aesthetics.

## Shared report format

To wrap an existing JSON result in the common report metadata contract, run python tools/report_envelope.py --tool reaper --version VERSION < result.json. Keep the tool-specific result unchanged. Tests live in tests/test_report_envelope.py.

## Independent approval

All non-trivial changes follow the [PNO independent approval protocol](docs/INDEPENDENT_APPROVAL_PROTOCOL.md). Automated CI success is not independent approval. Reviews count only when they attest the exact current head SHA, declare conflicts and identify concrete evidence. Reaper changes affecting language semantics, parser/lowering, canonical IR/Span, VM/bytecode, native backend, ABI/DABI, borrow/regions or MMIO/DMA/IRQ contracts use the high-assurance path in the PNO policy.
