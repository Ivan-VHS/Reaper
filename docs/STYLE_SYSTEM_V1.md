# Reaper Modern Style System v1

**Identifier:** reaper.style/1  
**Status:** implemented presentation/tooling profile  
**Owner:** Reaper  
**Compatibility:** no grammar, runtime, type-system, ABI, permission, or evaluation-order changes

## Purpose

The style vocabulary describes how Reaper source should look and how the developer experience should feel. It is not a list of reserved words. Visual taste, time-related adjectives, marketing claims, and engineering capabilities are different categories and must not be mixed into the executable grammar.

The style system has two layers:

1. Style taxonomy: a stable vocabulary for describing the language's visual and developer-experience direction.
2. Executable formatting profiles: deterministic formatter settings selectable in the CLI, Python API, and language server.

## Taxonomy

| Family | Included characteristics | Engineering interpretation |
|---|---|---|
| Contemporary | contemporary, current, up-to-date, newest, next-generation, neo-modern | Keep defaults and tooling maintainable and aligned with current practices; do not promise automatic novelty |
| Minimal and refined | minimalist, clean-lined, uncluttered, sleek, polished, elegant, sophisticated | Reduce visual noise, preserve clear hierarchy, and avoid decorative syntax |
| Progressive | progressive, innovative, forward-looking, pioneering, experimental | Permit versioned experiments behind explicit profiles and conformance gates |
| Digital and connected | digital-first, online, networked, cloud-based, API-driven, interoperable | Improve editor, tooling, package, and integration contracts |
| Human-centered | intuitive, accessible, ergonomic, user-friendly, human-centered | Make diagnostics, formatting, completion, and navigation consistent and understandable |
| Adaptive architecture | modular, scalable, configurable, flexible, adaptive, integrated, unified | Prefer explicit composition, stable interfaces, and predictable configuration |
| Technical rigor | analytical, evidence-based, data-driven, systematic, empirical | Require tests, reproducible measurements, and evidence for capability claims |
| High-performance | optimized, efficient, streamlined, high-performance, low-overhead | Optimize measured hot paths without weakening correctness or safety |
| Design heritage | Bauhaus, Scandinavian, Nordic, Art Deco, brutalist, constructivist, retro-modern | Offer optional editor themes and documentation aesthetics, not different language semantics |
| Future-facing | futuristic, AI-powered, quantum, robotic, cybernetic, future-ready | Treat as capability labels only when the corresponding implementation exists and is verified |
| Sustainability | eco-friendly, sustainable, renewable, low-carbon, energy-efficient | Use only for measurable host/toolchain properties, never as an unsupported language claim |
| Distinctive craft | original, inventive, bespoke, distinctive, expressive, refined | Support clear authoring conventions while keeping the grammar canonical |

Words such as world-class, flawless, unprecedented, best-in-class, industry-first, or future-proof are not implementation states. They must not appear as verified capability claims without an explicit, independently reviewable acceptance criterion.

## Executable profiles

| Identifier | Indentation | Maximum consecutive blank lines | Intended use |
|---|---:|---:|---|
| neo-modern | 4 spaces | 1 | Balanced default for everyday development |
| minimal | 2 spaces | 1 | Light, uncluttered source presentation |
| compact | 2 spaces | 0 | Dense files, small screens, and concise diffs |
| expressive | 4 spaces | 2 | Spacious grouping in long-form source |
| classic | 4 spaces | 2 | Familiar, conservative presentation |

Profile identifiers are exact and stable. The registry is immutable at runtime. An unknown identifier is rejected with the list of supported identifiers; the formatter never guesses or silently falls back to a different style.

## Usage

List profiles:

~~~sh
reaper-format --list-styles
~~~

Preview a file using the default style:

~~~sh
reaper-format examples/flow.rpr
~~~

Preview with a selected profile:

~~~sh
reaper-format examples/flow.rpr --style minimal
~~~

Check formatting in CI without changing the file:

~~~sh
reaper-format examples/flow.rpr --style neo-modern --check
~~~

Apply formatting in place:

~~~sh
reaper-format examples/flow.rpr --style expressive --write
~~~

The Python API is also available:

~~~python
from reaper.formatter import format_document

formatted = format_document(source, style="minimal")
~~~

Language Server Protocol clients may pass the Reaper-specific formatting option reaperStyleProfile alongside the standard tabSize option. When it is present, the named Reaper profile controls indentation; otherwise the standard LSP tab size remains in effect.

## Safety and compatibility contract

- Every profile uses the same Reaper lexer.
- Formatting changes indentation, trailing whitespace, blank-line density, and the final newline only.
- Token spellings, token order, comments, string contents, and program meaning are not rewritten.
- The formatter keeps the 2 MiB source limit and 128-level nesting limit.
- No automatic import reordering, expression rewriting, line wrapping, type inference, code execution, or code generation is performed.
- Profiles cannot change grammar, type rules, evaluation order, diagnostics, module behavior, permissions, runtime limits, or ABI contracts.
- The same source must produce the same formatted output for the same profile and formatter version.

A future formatter that introduces line wrapping or syntax-aware layout must add source-map and token-preservation tests before being enabled by default.
