# Reaper — Flow-First Language Pipeline

**Document type:** Product Core contract v1  
**Status:** Architecture target and consolidation guide; current compiler, runtime, native backend and self-hosting maturity remain separate claims.

## Signature feature

Reaper turns authored `.rpr` source into structured, inspectable program intent. Its defining feature is one **flow-first language pipeline**: syntax, semantic analysis, diagnostics, execution and tooling all consume the same canonical language model.

## Canonical product flow

1. Read source through a safe, explicit file operation.
2. Parse it into the canonical syntax representation.
3. Perform semantic and type analysis, producing stable diagnostics.
4. Build the project's canonical intermediate representation where implemented.
5. Execute or validate through the documented runtime path.
6. Expose the same language behavior through CLI, Studio, tests and versioned integrations.

## One language core

- **Language core:** owns grammar, parser, semantic/type rules, canonical program structures and diagnostic identity.
- **Conformance layer:** owns golden fixtures and behavior tests; it is the authority for CLI/Studio parity.
- **CLI and Studio:** are adapters over language services. Editing, saving and formatting a file must never execute it implicitly.
- **NEKO:** remains a language-native container capability with explicit v1/v2 compatibility rules.
- **Hyter:** consumes bounded framework descriptors and emits verified plans; it does not become a second compiler or claim universal cross-language source fusion.
- **ImageForge:** remains an optional local image-generation service with its own model/backend prerequisites, not part of the language compiler's mandatory runtime.

## Integration rules

- Keep one canonical source of syntax, type and diagnostic semantics.
- Preserve stable `RPR-E####` codes where they are actually defined.
- Do not duplicate parsing or language rules in the editor, CLI, integrations or build scripts.
- Pin cross-project contracts and schemas; optional integrations must fail explicitly when unavailable.
- Keep save/format, validation and execution as distinct operations.
- Reuse existing language/runtime modules; introduce a new subsystem only for a demonstrated missing capability.

## Acceptance gates

- The same fixture produces the same parse/type result in CLI, Studio and conformance tests.
- Diagnostics retain stable code, path, line/column and actionable recovery information.
- File editing preserves atomic-save and symlink-safety guarantees.
- Optional integrations can be absent without breaking the base language workflow.
- Compiler, runtime, native backend, packaging and self-hosting status are reported independently.

## Product boundary

Reaper is the programming language and its toolchain. It does not claim a dependency-free bootstrap, a fully native compiler or universal native code generation unless those capabilities are implemented and verified by the matching tests.
