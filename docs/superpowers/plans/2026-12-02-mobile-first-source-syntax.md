# Mobile-First Source Syntax Implementation Plan

> **For agentic workers:** Use this plan task-by-task; every task must keep its source tests and documentation in sync.

**Goal:** Make every first-party VHS language or DSL directly authorable from an ordinary desktop and phone keyboard.

**Architecture:** Establish one shared ASCII-first source standard, then migrate the custom DSLs whose parsers still require glyphs or decorative punctuation. Preserve standard implementation-language grammars and preserve Unicode in comments, strings and rendered mathematical presentation.

**Tech Stack:** Reaper C17 GodRa frontend, Pytyliki C11 syntax frontends, repository Markdown, CTest and GitHub Actions.

**Spec:** `docs/MOBILE_KEYBOARD_SOURCE_STANDARD_V1.md`

## Global Constraints

- Canonical syntax tokens and identifiers are ASCII-only.
- Keywords use lower-case English words.
- New identifiers prefer `snake_case`.
- UTF-8 remains allowed in comments and quoted strings.
- Version every incompatible source/AST change.
- Preserve mathematical semantics, hardware safety boundaries, stable IDs and provenance.
- Do not add third-language runtime dependencies or generated wrappers.

## Review Focus

- UTF-8 in comments or strings must remain valid while UTF-8 syntax tokens are rejected.
- Legacy punctuation must not be silently interpreted as a new token.
- Nested frame/block parsing must retain correct nesting and source locations.
- JSON AST schema changes must be versioned with the source grammar.
- CLI and example fixtures must use exactly the canonical syntax accepted by the parser.

---

### Task 1: Reaper and GodRa

**Files:** `src/godra.c`, `include/reaper/godra.h`, `tests/test_godra.c`, `examples/godra_nijenhuis.gdr`, `docs/GODRA_LANGUAGE_SPEC.md`.

- [ ] Use the word token `maps_to` instead of the ASCII arrow in operator lambdas.
- [ ] Increment the GodRa source version to 0.2.0.
- [ ] Keep the ASCII-only lexer and UTF-8 comments/strings boundary.
- [ ] Test canonical syntax and non-ASCII rejection.

### Task 2: Pytyliki syntax profiles

**Files:** QCS lexer/parser/tests/examples; Iron Syntax catalog/parser/tests/examples; system-array parser/header/tests/CLI smoke fixture.

- [ ] Replace QCS bracket-at framing with `frame ...` and `end` keywords.
- [ ] Replace QCS `&+` example arithmetic with ordinary `+`.
- [ ] Replace Iron Syntax decorative markers with plain lower-case word records and version its AST.
- [ ] Make `system_array` the only canonical system-array spelling and reject decorative framing.
- [ ] Keep hardware actions outside the syntax parser; parsing remains syntax/data validation only.

### Task 3: Cross-repository language profiles

**Files:** Kaskad, VentuSample, DAK and OPlague language/profile documentation.

- [ ] Link each language profile to the shared standard.
- [ ] Ensure examples use the canonical keyboard-friendly spelling.
- [ ] State that display mathematics is not mandatory source syntax.

### Task 4: Verification and release

- [ ] Run focused CTest targets and complete repository suites.
- [ ] Run clean native builds on supported Windows and Linux CI targets.
- [ ] Confirm no mandatory first-party DSL example contains Unicode syntax or decorative framing.
- [ ] Publish source/AST migration notes and exact CI evidence.
