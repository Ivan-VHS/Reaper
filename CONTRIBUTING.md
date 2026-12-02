# Contributing to Reaper

Reaper is a flow-first language with a Python compatibility reference runtime and a separately evolving native C17 track. Keep syntax, semantics, diagnostics, runtime limits and language-service contracts aligned.

## Before opening a pull request

1. File a focused issue with a minimal `.rpr` example and the exact command or editor action.
2. Treat source files as untrusted input. Preserve parser, instruction, collection, text, heap and open-resource limits.
3. Do not describe a reserved token or roadmap entry as executable until parsing, runtime behaviour and tests all exist.
4. Keep diagnostic codes stable. Add a new code instead of repurposing an old one, and update `docs/errors/DIAGNOSTICS.md`.
5. Keep FFI disabled unless a user explicitly opts in.
6. Apply [Ivan-VHS Code Style](docs/IVAN_VHS_CODE_STYLE.md) and the shared [Psychoporter profile](https://github.com/Ivan-VHS/DuckOS/blob/main/docs/PSYCHOPORTER_CODE_STYLE.md). Preserve Reaper syntax, C/C++ idioms and the owning subsystem's established naming and formatting conventions.
7. Consult [CONSTITUTION.md](CONSTITUTION.md) for principles relevant to the change. Cite only materially applicable rules; roadmap and cultural rules are not compiler feature claims or automatic lint failures.

## Local verification

~~~sh
python -m unittest discover -s tests -v
python -m reaper --check examples/flow.rpr
git diff --check
~~~

When native components change, also configure and run the repository's CMake/CTest targets. If NOO TAH changes, run its Node.js compatibility workflow/tests as documented.

## Pull request expectations

Explain grammar and compatibility impact, resource bounds, diagnostics, runtime behavior and test coverage. Include a short .rpr example for syntax changes. Do not promote partial native C17 behavior to full language support.

## Security

Do not commit secrets or untrusted native libraries. Treat DAP launches and explicitly enabled FFI as execution of trusted local code. See [SECURITY.md](SECURITY.md).
