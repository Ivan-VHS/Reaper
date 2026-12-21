# МОСТ v1 — layered Russian frontend architecture

**Status:** implementation contract / staged; not a claim that every stage is already executable.  
**Canonical language:** Reaper. **Surface profile:** `most-ru`.  
**Authority:** `docs/LANGUAGE_CANON.md`, `language/language-canon.v1.json`, `language/most_keyword_aliases.json`.

## 1. Non-negotiable architecture

МОСТ is a source profile for Reaper, not a second language implementation. Its responsibility is to translate registered Russian spellings into canonical Reaper tokens. Parser, AST, type system, semantic rules, canonical IR, runtime, ABI, and capability model remain shared. No parallel МОСТ compiler/runtime is introduced.

The frontend is a sequence of independently testable modules:

`UTF-8 source → source map + normalized lexical view → token stream → canonical parser → AST → semantic/type checks → canonical IR → verifier → Reaper runtime/backend`

Diagnostics and source provenance travel with every token and AST/IR node. The diagnostics/bridge layer is cross-cutting and does not become a second evaluator.

## 2. Layer contracts

### L1 — UTF-8 source and lexical normalization

Input is a bounded byte slice, never an implicitly NUL-terminated unbounded string.

Responsibilities:
- Validate UTF-8 strictly; reject overlong sequences, surrogate encodings, invalid continuation bytes and truncated code points.
- Preserve original source bytes and build source spans. Span offsets are **byte offsets**; line and column are **1-based Unicode scalar positions**. CRLF counts as one newline; LF and CR are handled consistently.
- Tokenize strings/comments before keyword normalization. String literal payloads, escape sequences, comments and emitted user text preserve original spelling, including `ё/Ё`.
- For an unquoted identifier/keyword candidate only, apply the profile's deterministic case policy and optional Cyrillic `ё → е` fold. The fold is locale-independent and does not rewrite source bytes.
- Keep both `raw_lexeme` and `lookup_key`; canonical token spelling is separate.
- Never apply stemming, transliteration, grammatical-case inference or fuzzy matching.

Recommended bounded profile defaults (runtime configuration may lower them; increases require explicit profile configuration): source 1 MiB; tokens 100,000; identifier 256 UTF-8 bytes; string literal 256 KiB; nesting 256. Overflow produces a typed diagnostic before allocation or recursion.

### L2 — Versioned keyword/type/operator registry

`language/most_keyword_aliases.json` remains the single registry. Each entry maps an exact source spelling to one canonical Reaper token and records maturity (`runtime`, `lexical_reserved`, `specified`, `partial`, `deprecated`).

Rules:
- Registry validation rejects duplicate normalized spellings, unknown canonical targets, unsupported maturity values and alias cycles (aliases map directly; chains are forbidden).
- All synonyms converge on one canonical token/AST node. Synonyms do not create overloads or semantic variants.
- Add aliases in small curated groups. Example: `истина` and approved `правда` map to canonical `true`; `ложь` and approved `неправда` map to `false`. Only add the latter spellings after registry, validator and conformance fixtures are updated.
- Type words such as `целое`, `строка`, `булево` may map only to already-defined Reaper type IDs. If the canonical type or grammar form is absent, mark the alias reserved; do not pretend it is executable.
- An alias marked reserved must be rejected by parser with “зарезервировано, но пока не поддерживается”, not silently accepted.
- Registry version and profile version are embedded in compiler metadata and conformance output.

### L3 — Shared parser, semantic analysis and bounded execution

The lexer emits canonical tokens; the existing Reaper parser consumes them. No Russian-specific grammar branches should be added to the parser beyond profile-neutral canonical token handling.

Parser contract:
- Build the same canonical AST for equivalent Reaper and МОСТ programs.
- Use the precedence/associativity in `language/language-canon.v1.json`. `::` is the canonical left-associative pipeline and means “insert left value as first argument of right call”; `|>` and `~>` remain non-canonical.
- Grammar failures carry expected token-set, actual token and source span. Missing braces, parentheses, separators and unknown words are distinct error codes.
- Enforce parser recursion/nesting limits and recover only at documented synchronization points; never execute a partial AST after parse failure.

Semantic checks, before execution/codegen:
- Resolve lexical scopes and declarations; diagnose unknown, duplicate, shadowing-policy violations and writes to immutable bindings.
- Verify argument arity, function return paths, type compatibility, operator domains and pipeline-call shape.
- Use checked arithmetic; define overflow behavior from the canonical Reaper contract (diagnostic/failure, never C signed-overflow UB). Reject division by zero.
- For collections, indices, dimensions and slices, validate bounds before access and guard multiplication/addition used for allocation sizes.
- Reserved or partially implemented constructs fail closed.

Execution is bounded by a single explicit `ExecutionLimits` object: instruction/step budget, call depth, heap bytes, collection length, output bytes and host-call budget. Limits are checked at allocation, loop back-edge, function entry, collection growth and effect boundary. Exhaustion is a stable runtime error, not a crash or an unbounded retry. Host I/O remains capability-gated.

### L4 — Diagnostics, source maps and bridges

A diagnostic is structured data first, localized text second:

`{ code, severity, phase, span, message_key, expected[], actual, notes[] }`

Russian renderer MUST include `файл:строка:колонка`, short cause, expected form/type and actual value where safe. It must not expose raw English stack traces to end users. Keep stable machine codes and an English-neutral message key for IDE/CI.

Bridge outputs:
- **Canonical AST/IR bridge:** profile-specific tokens disappear after normalization; source spans and original spellings remain attached as provenance.
- **Transpilation bridge:** lower only verified canonical IR to a registered target. Unsupported nodes are hard errors; no fallback or guessed translation.
- **Runtime bridge:** uses the same Reaper runtime and execution limits. МОСТ must not bypass permissions, ABI checks or resource accounting.
- Generated artifacts include source-map links from target locations to original Russian spans.

## 3. Syntax surface and clarity policy

- Identifiers use one fixed lexical rule (Unicode XID if already supported by the Reaper lexer; otherwise the current documented ASCII/Cyrillic subset). No inflected identifier variants.
- Keyword lookup is case-insensitive only if the selected profile explicitly says so; otherwise match the documented lowercase form. Do not depend on machine locale.
- `ё` folding applies to identifiers/keywords as a lookup equivalence, not to literals or display text. A declaration pair that collides after folding is a compile-time duplicate-name error.
- Word operators `и`, `или`, `не` map to canonical `and`, `or`, `not`; their precedence is inherited exactly from Reaper.
- Parentheses are required when mixed precedence could surprise readers. No morphology-driven implicit argument or case conversion.

## 4. Example (surface profile)

```reaper
функция сумма(числа) {
    пусть итог := 0
    для число в числа {
        итог :: прибавить(число)
    }
    вернуть итог
}

пусть данные := [1, 2, 3]
вывести данные :: сумма()
```

This is an illustrative target syntax only. Each word not already marked executable in the registry must remain reserved until parser/runtime support and tests prove it. The example MUST NOT be advertised as runnable before that gate passes.

## 5. Implementation sequence and acceptance gates

### Phase A — inventory and freeze compatibility
Inspect the alias registry, Python reference lexer/parser/runtime, C17 lexer/parser, canonical AST/IR, CLI and CI. Record actual gaps; do not replace existing APIs or create a second runtime. Add a conformance matrix for each alias: token mapping, parser acceptance, semantic support, runtime support.

### Phase B — lexer and registry hardening
Add strict UTF-8 tests, byte/scalar source-map tests, CRLF tests, ё preservation/folding tests, normalized-name collision tests and hard-limit tests. Validate registry against canonical token IDs and maturity.

### Phase C — parser and AST provenance
Add golden canonical-AST fixtures for identical Reaper/МОСТ programs. Add negative cases for unknown keywords, incomplete delimiters, malformed expressions and unsupported reserved aliases. Verify deterministic AST serialization.

### Phase D — semantics and bounded runtime
Add scope/type/arity/return checks, checked arithmetic, index and dimension boundary tests, and execution-limit tests. Compare reference interpreter and VM for observable equivalence; native C17 path must pass differential tests for each claimed feature.

### Phase E — diagnostics and bridges
Add stable diagnostic IDs and Russian renderer tests. Verify source-map fidelity, target bridge rejection of unsupported IR, and capability/limit propagation into every runtime/backend.

### Phase F — conformance corpus and release
Maintain `tests/fixtures/most/` with positive, negative, boundary and differential fixtures. CI validates registry/schema, runs lexer/parser/type/runtime tests, checks canonical AST equivalence and ensures documentation/support maturity is synchronized.

## 6. Definition of done

A feature is **implemented** only when all of the following are true:
1. Registry entry and schema validation pass.
2. Lexer and parser produce the documented canonical AST.
3. Semantic/type checks reject invalid programs before side effects.
4. Runtime or backend executes the supported form with explicit limits.
5. Positive, negative, boundary and source-position tests pass.
6. Reference interpreter/VM/native backend differential checks pass where applicable.
7. Russian diagnostics and documentation state the exact maturity.

The existing 54-entry alias catalog and its current runtime/reserved split remain authoritative until individual entries are promoted by these gates. This document does not promote reserved aliases by wording alone.
