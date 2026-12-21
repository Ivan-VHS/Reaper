---
applyTo: "**/*.rpr,**/*.harw,**/*.py,**/*.c,**/*.h,**/*.swift,**/*.mjs,**/*.js,**/*.lua,**/*.java,**/*.sh,**/*.html,**/*.css,**/*.qss"
---

# Reaper — language-aware engineering harness

Read `AGENTS.md`, `.github/copilot-instructions.md`, the normative language specification, semantic-core contract and nearest tests before changing code.

## Language ownership and rules

- **Reaper (`.rpr`) is canonical** for general policy, application logic, compiler semantics and cross-project orchestration. The language specification and conformance suite define behavior; bootstrap/reference runtimes are implementations to verify against them.
- Preserve source spans, byte offsets, SourceMap, diagnostics, typed IR provenance and evaluation/effect semantics across compiler stages. A change to serialized formats, diagnostics, ABI or public syntax requires a versioned migration and compatibility tests.
- **Python (`.py`)** is host tooling/reference implementation. It must not silently become the semantic authority when it diverges from the specification or native backend.
- **C (`.c`, `.h`)** implements native runtime/compiler mechanisms. Keep hosted and freestanding boundaries explicit; validate pointer lifetime, arithmetic overflow, alignment, resource budgets and FFI ownership.
- **Swift (`.swift`)**, **Java (`.java`)**, **JavaScript/MJS (`.js`, `.mjs`)** and **Lua (`.lua`)** are integration/editor/adapter surfaces. Preserve the documented Reaper file and protocol contracts; do not reimplement the language semantics without conformance fixtures.
- **Shell (`.sh`)** is orchestration only; use quoted arguments, avoid `eval`, and never pass secrets through logs.
- **HTML/CSS/QSS** are presentation surfaces. Keep accessibility, keyboard operation, reduced-motion support and behavior parity; no UI-only test proves compiler/runtime behavior.

## Eval-driven verification

- Add positive, negative, malformed-source, boundary, deterministic replay and diagnostic-stability tests for semantic changes.
- Compare the reference interpreter, VM and native backend only where each path is implemented; report coverage separately.
- Run the focused Reaper tests first, then repository CI and cross-repository contract checks.
- Use Python unittest/compile checks for host tooling, CMake/CTest for native targets, Swift/Java package tasks only where manifests exist, Node tests for JS/MJS packages, Lua's existing harness, and shell syntax checks.
- Record exact commands and actual output. Never call a feature self-hosted, native, sandboxed or production-ready without fresh evidence.

Do not add speculative language features or parallel policy engines. Keep capability-bearing I/O, process, network, clock, device and shell effects explicit and budgeted.