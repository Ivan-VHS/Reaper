# Mobile-Keyboard Source Standard v1

**Status:** normative source-design standard for first-party VHS languages and DSLs  
**Version:** 1.0.0  
**Scope:** Reaper, GodRa, Pytyliki syntax profiles, Kaskad source DSLs, QCS, Ventu and DAK language profiles

## 1. Purpose

Every first-party source language must be usable from an ordinary desktop keyboard and a standard mobile phone keyboard. A user must not need a mathematical-symbol palette, compose-key sequence, copied Unicode glyph or decorative character map to enter valid source.

The standard governs authored language syntax and configuration DSLs. It does not redefine the grammar of standard implementation languages such as C, C++, Python or Rust.

## 2. Canonical source alphabet

- Canonical keywords are lower-case English ASCII words.
- Identifiers match `[A-Za-z_][A-Za-z0-9_]*` in the canonical `.rpr` profile; lower-case `snake_case` is preferred for new identifiers.
- The explicit `.rpru` Reaper profile is an opt-in exception for Unicode identifiers using the pinned `XID_Start` / `XID_Continue` tables. Keywords and operators remain canonical ASCII; no normalization or spelling inference is performed. This does not widen `.rpr`.
- Numbers use ASCII digits and a dot for decimal fractions.
- Whitespace is ordinary space, tab or newline.
- UTF-8 is permitted inside quoted strings, comments, documentation and localized UI labels.
- Non-ASCII source keywords are permitted only in an explicitly selected, versioned language profile with exact aliases, a dedicated extension or explicit profile selection, and conformance tests. Such aliases never become global keywords.

## 3. Preferred input tiers

**Tier A — letters and digits:** keywords, identifiers, literals, units and named operations. This is the default for new syntax.

**Tier B — common punctuation:** `_`, `=`, `+`, `-`, `*`, `/`, `%`, `(`, `)`, `[`, `]`, `{`, `}`, `.`, `,`, `:` and `;`. Use only where they remove ambiguity or materially improve readability.

**Tier C — avoid in new syntax:** repeated sigils, multi-character punctuation sequences, punctuation used as hidden framing, and tokens that require a special mobile symbol panel. Existing Tier C syntax is migrated through a versioned compatibility change, never silently reinterpreted.

## 4. Word-first mathematical notation

Prefer readable words or named calls:

| Avoid as required source | Use |
|---|---|
| `Σ values` | `sum(values)` |
| `λ -> expression` | `maps_to` or a named function |
| `⊗` | `tensor_product(a, b)` |
| `⊕` | `direct_sum(a, b)` |
| `∘` | `compose(a, b)` |
| `≡` | `==` |
| `≤` / `≥` | `<=` / `>=` |
| `⇒` | `implies` |
| `∧` / `∨` / `¬` | `and` / `or` / `not` |
| `x²` | `pow(x, 2)` |

The table is a design mapping, not a licence to accept multiple spellings. Each language has one canonical source spelling for each operation.

## 5. Forbidden mandatory source forms

New first-party syntax must not require:

- Greek letters, mathematical Unicode operators, typographic arrows, superscripts, subscripts or combining marks.
- Decorative framing sequences such as `[@ ... @]`, `P)-`, `^^^`, `//*`, or punctuation-only record prefixes.
- Emoji, zero-width characters, non-breaking spaces or homoglyphs.
- Unicode punctuation or glyph aliases that silently normalize to an ASCII operator. Exact word aliases are allowed only under the explicit profile rule in §2.
- Long punctuation sequences whose meaning cannot be inferred from their surrounding words.

## 6. Presentation is not source

IDE rendering may display a formula using conventional mathematical typography, but the canonical source buffer and the copied/exported source must always use the ASCII spelling. A pretty-print view must never silently rewrite a source file or change its meaning.

Comments and strings preserve UTF-8 content. Identifiers and syntax tokens do not.

## 7. Compatibility and migration

- Existing language semantics and data identifiers must be preserved.
- Breaking source spelling changes require a language-version or syntax-contract version increment, explicit migration notes and updated fixtures.
- Legacy spellings may be supported only by an explicitly selected import/migration mode. They must not remain competing canonical spellings.
- Parsers must reject malformed and non-ASCII syntax rather than guessing user intent.
- IDE completion, formatting, diagnostics, CLI examples and conformance tests must use the canonical mobile-friendly spelling.

## 8. Acceptance tests

A first-party language profile is compliant only when it has tests for:

1. A representative program written using the canonical mobile-friendly source spelling.
2. Rejection of non-ASCII syntax tokens and identifiers in the canonical profile.
3. Acceptance of only registered exact localized aliases in the explicitly selected alias profile, including negative tests for unknown spellings.
4. Acceptance of UTF-8 text inside comments and quoted strings, where the language supports them.
5. Rejection of legacy decorative syntax in the canonical mode.
6. Stable source positions and clear migration diagnostics.
7. Examples and editor snippets that match the parser's actual accepted grammar.

## 9. Ownership

The language owner is responsible for the grammar, parser, editor services, formatter, examples and conformance corpus. A document declaring keyboard-first syntax is not evidence of implementation until those components agree.
