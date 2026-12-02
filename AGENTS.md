# Reaper repository agreement

Reaper is the canonical language for VHS application behavior, domain logic, policy and orchestration. Pytyliki is the only companion language for native mechanisms and target-specific execution.

## Language and ownership

- New executable product logic and canonical tests must be authored in Reaper or Pytyliki.
- In this repository, prefer .rpr for language, runtime, tooling, policy, workflow and application behavior.
- Delegate low-level memory, numeric/DSP kernels, processor/device access, MMIO/DMA/IRQ and native ABI mechanisms to Pytyliki through explicit, versioned contracts.
- Do not add new Python, C/C++, Rust, JavaScript/TypeScript, Lua, Java, Go, PowerShell or shell-program implementations as permanent product/runtime dependencies.
- Existing non-target sources are migration/bootstrap material. Keep them only while required for compatibility or parity; do not remove them before the replacement is independently verified.
- Declarative build configuration, workflow YAML, schemas, JSON data and documentation are not executable product implementations. Do not hide helper programs in workflow steps or build scripts.

## Engineering rules

- Choose names that explain a value's role and a function's responsibility.
- Prefer direct control flow and cohesive modules over clever compression or speculative abstractions.
- Keep public language semantics, diagnostics, serialized formats, module contracts, ABI and evaluation order explicit and versioned.
- Preserve source byte offsets, spans and SourceMap data through every compiler stage.
- Keep effects and capabilities explicit. No implicit file, process, network, clock, device, shell or native-library access.
- Bound input, recursion, collections, execution budgets and resource use.
- Inspect callers, contract schemas and tests before changing public structures.
- Keep native FFI opt-in, version/size checked and restricted to trusted libraries with explicit ownership.
- Preserve licenses, authorship, attribution and provenance for all imported materials.

## Verification and delivery

- Add positive, negative, malformed-input, boundary and deterministic replay tests for each behavior change.
- Prefer Reaper-native test fixtures; use Pytyliki for native mechanism and ABI tests.
- During migration, compare replacement behavior against the legacy baseline; do not treat legacy-only tests as migration evidence.
- Run the narrowest affected checks, the repository suite and cross-repository contract checks when available. Report commands and results exactly.
- Keep changes small and reviewable. Do not mass-rename, bulk-format or change generated files without updating their source of truth.
- Never claim self-hosting, backend parity, real hardware access or completion without fresh build/test evidence.
- Keep main protected. Use focused branches and reviewable pull requests; do not bypass required checks or approvals.

## Architectural naming

Apply [Infernal Style naming standard](docs/INFERNAL_NAMING_STANDARD.md) to code and repository structure. For every candidate rename, record the A/B/C alternatives, selected name, rationale, compatibility impact and verification. Preserve established language conventions, public contracts and repository-specific boundaries; do not rename for decoration.


## ASCII-first source syntax

- First-party language source, identifiers and syntax tokens intended for manual entry must use ASCII words and ordinary keyboard punctuation; identifiers use [A-Za-z_][A-Za-z0-9_]*.
- Prefer lower-case English keywords and named calls over required Unicode glyphs, mathematical symbols, combining marks, or ornamental punctuation.
- UTF-8 remains valid in strings, comments, documentation and UI labels.
- Standard implementation languages keep their own standard grammar; this policy governs custom source languages and DSLs.
