# Programming Mechanisms Vocabulary v1

**Version:** 1.0.0  
**Status:** specified metadata catalog; no parser, compiler or runtime behavior is added by this document.

## Purpose

This catalog preserves the twenty supplied labels as one controlled terminology family for a software/code-authoring system. It gives Reaper Studio, documentation, search and future tooling a stable concept identifier without multiplying language syntax.

The machine-readable registry is [`language/programming_mechanisms.v1.json`](../language/programming_mechanisms.v1.json); its structure is defined by [`programming-mechanisms.v1.schema.json`](../schemas/programming-mechanisms.v1.schema.json).

## Canonical concept

- **ID:** `software_code_authoring_system`
- **Owner:** Reaper
- **Consumer:** Pytyliki may mirror the registry for static inspection and documentation.
- **Resolution:** exact label metadata only. No stemming, fuzzy matching, inflection guessing, transliteration or implicit synonym resolution.
- **Execution:** none. Labels do not become keywords, operators, macros, built-ins, generated code or permissions.

## Vocabulary

| ID | Label | Role |
|---|---|---|
| pm-001 | Programming Source Code Device | `source_authoring` |
| pm-002 | Software Development Program Code Apparatus | `software_development` |
| pm-003 | Code Writing Programming Code Mechanism | `code_authoring` |
| pm-004 | Computer Programming Computer Code Engine | `programming_engineering` |
| pm-005 | Software Engineering Software Code Equipment | `software_engineering` |
| pm-006 | Program Authoring Codebase Machinery | `program_authoring` |
| pm-007 | Code Generation Script Automaton | `code_generation` |
| pm-008 | Code Implementation Instructions Robot | `code_implementation` |
| pm-009 | Algorithm Design Commands Computer | `algorithm_design` |
| pm-010 | Scriptwriting Syntax Processor | `syntax_processing` |
| pm-011 | Source Coding Program Instructions Hardware | `source_coding` |
| pm-012 | Application Development Machine Code System | `application_development` |
| pm-013 | Program Development Assembly Code Instrument | `program_development` |
| pm-014 | Software Construction Binary Code Appliance | `software_construction` |
| pm-015 | Code Crafting Executable Code Contraption | `code_crafting` |
| pm-016 | System Programming Code Structure Construct | `system_programming` |
| pm-017 | Algorithmic Programming Code Syntax Machine Unit | `algorithmic_programming` |
| pm-018 | Code Creation Programming Script Computing Device | `code_creation` |
| pm-019 | Program Synthesis Software Instructions Processing Unit | `program_synthesis` |
| pm-020 | Software Implementation Algorithmic Instructions Mechanical System | `software_implementation` |

## Language and compiler boundary

Reaper retains one canonical grammar and the existing `craft / make / vary / change / yield / emit` source vocabulary. This registry is a descriptive concept layer only. A future alias or executable syntax proposal must independently satisfy the grammar, Semantic Core, parser, diagnostics, IR, formatter, LSP, VM/native conformance and migration gates in [Expressive Precision](EXPRESSIVE_PRECISION_SYNTAX_V1.md) and [Reaper Grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md).

Do not infer that any listed phrase names a shipped compiler, generator, IDE, robot, hardware device or code-emission backend.

## Acceptance checks

1. Exactly twenty unique stable IDs and exact labels are present.
2. The JSON registry validates against its schema.
3. Consumer copies retain the same labels, IDs and roles.
4. No parser, token, keyword, runtime or ABI behavior changes solely from adding this catalog.
