# Reaper Pattern System v1

**Status:** design proposal. The API, parser nodes, pattern IR, VM opcodes, native C17 backend and standard-library functions described here are not implemented by this document. Do not treat examples below as executable on the current `main` branch.

**Influence:** SNOBOL4 pattern construction and subject matching, redesigned around Reaper's explicit bindings, `craft` functions, `::` data flow, typed IR, diagnostics and bounded execution. This is a clean-room design, not a SNOBOL4 compatibility mode.

## 1. Purpose

RPS makes text recognition a first-class, composable operation. A pattern is an immutable value; a subject is immutable text; matching produces an explicit result with source spans and named captures.

The design adopts the useful ideas behind `ANY`, `NOTANY`, `SPAN`, `BREAK`, `ARB`, `ARBNO`, concatenation, alternation, and match-time capture. SNOBOL4's `P . V` and `P $ V` differ in when their assignment takes effect. RPS deliberately avoids both forms of hidden mutation: captures are staged privately and become observable only when the selected match succeeds.

RPS is intended for protocol records, log lines, configuration formats, compiler diagnostics, source preprocessors, command output, data interchange and bounded text transformations.

## 2. Design invariants

1. **Patterns are values.** Building a pattern performs no scan, output, I/O or mutation.
2. **Matching is explicit.** A program calls `match_text`, `full_match_text` or `scan_text`; a string is never matched implicitly.
3. **Captures are transactional.** Failed alternatives and failed matches publish no partial captures.
4. **No implicit bindings.** A capture never creates or overwrites a local variable. It is read from the returned `PatternMatch`.
5. **No silent coercion.** Text, bytes, integers and pattern values are distinct. Conversion is explicit.
6. **Deterministic selection.** The same pattern and subject under the same RPS version and limits produce the same selected match and captures.
7. **Bounded execution.** Pattern size, nesting, subject length, match steps, number of results, capture volume and table capacity are limited.
8. **One semantic contract.** Reference evaluation, bytecode VM and native backends must agree on match selection, captures, spans, errors and quotas.
9. **Source fidelity.** Matching never rewrites the subject. A replacement creates a new text value.
10. **No hidden effects.** Pattern evaluation cannot read files, access the network, inspect clocks, call host functions or mutate external state.

## 3. Reaper-native surface

RPS uses named constructors rather than importing SNOBOL4's adjacent-pattern notation or overloading `|`. This preserves Reaper's existing operator roles: `::` passes the subject as the first argument, while `craft`, `make`, `vary`, `change`, `when` and `yield` retain their current meanings.

The following is the proposed API shape, not a claim that these functions are present:

| Constructor | Meaning | SNOBOL4 concept |
|---|---|---|
| `literal(text)` | exact literal text | string pattern |
| `any_of(chars)` | exactly one scalar from a set | `ANY` |
| `not_any_of(chars)` | exactly one scalar outside a set | `NOTANY` |
| `span(chars)` | one or more scalars from a set | `SPAN` |
| `break_before(chars)` | non-member run ending immediately before a delimiter; fails if no delimiter is found | `BREAK` |
| `length(n)` | exactly `n` Unicode scalar values | `LEN` |
| `remainder()` | the rest of the subject | `REM` |
| `arbitrary(min, max)` | any scalar sequence within explicit bounds | bounded `ARB` |
| `repeat(pattern, min, max)` | bounded repetition | `ARBNO` / repetition |
| `sequence(p1, p2, ...)` | concatenate patterns | adjacency |
| `choice(p1, p2, ...)` | ordered alternatives | `|` |
| `optional(pattern)` | zero or one occurrence | optional pattern |
| `capture(name, pattern)` | capture one named span | `P . V`, but transactional |
| `capture_each(name, pattern)` | collect repeated spans as a list | repeated capture extension |
| `lookahead(pattern)` | test without consuming input | zero-width assertion |
| `end()` | succeed only at end of subject | end-position assertion |

The initial standard library should keep the constructor set small. Aliases are not added merely to reproduce every historical spelling.

### 3.1 Matching and transformation functions

- `match_text(subject, pattern)` — try at offset zero; a successful prefix is sufficient.
- `full_match_text(subject, pattern)` — require the selected match to consume the entire subject.
- `scan_text(subject, pattern)` — find non-overlapping matches from left to right.
- `replace_first(subject, pattern, replacement)` — replace the first selected match.
- `replace_all(subject, pattern, replacement)` — replace all non-overlapping matches.
- `split_by(subject, pattern)` — split around delimiter matches, with explicit empty-field policy.
- `is_matched(result)` — test whether a result contains a match.
- `capture_text(result, name)` — retrieve a validated text capture.
- `capture_span(result, name)` — retrieve the source span of a capture.
- `capture_list(result, name)` — retrieve values produced by `capture_each`.

All functions return explicit typed results. The normative shape is `Result<Option<PatternMatch>, PatternError>` for one-match operations and `Result<List<PatternMatch>, PatternError>` for scans. Transformation functions return `Result<Text, PatternError>`. A replacement is either literal `Text` or a pure `craft` callback from one completed `PatternMatch` to `Text`; the callback runs only after a complete match has been selected and consumes the normal instruction budget. A missing capture, invalid pattern, exhausted quota or invalid replacement is not silently converted to empty text.

### 3.2 Example: SNOBOL-style decomposition, Reaper semantics

The following uses the proposed RPS functions with syntax already shaped like Reaper:

```reaper
craft parse_record(line) {
    make record_pattern := sequence(
        capture("key", span("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_")),
        literal("="),
        capture("value", remainder()),
        end()
    )

    make result := line :: full_match_text(record_pattern)
    when is_matched(result) {
        yield "key=" ++ capture_text(result, "key") ++
            "; value=" ++ capture_text(result, "value")
    }
    otherwise {
        yield "invalid record"
    }
}

emit parse_record("MODE=turbo")
```

This is a design example. `sequence`, `capture`, `full_match_text` and the other RPS functions must not be advertised as shipped until parser/runtime support and tests exist.

### 3.3 Example: ordered alternatives and scanning

```reaper
make token_pattern := choice(
    capture("keyword", sequence(
        literal("when"),
        lookahead(choice(any_of(" \t\n"), end()))
    )),
    capture("identifier", sequence(
        span("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_"),
        repeat(any_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_0123456789"), 0, 63)
    ))
)

make matches := source :: scan_text(token_pattern)
```

Alternatives are ordered. The first alternative that satisfies the complete enclosing pattern wins according to the RPS match-selection rule. A failed alternative discards all of its pending captures before the next alternative is attempted.

## 4. Match-selection semantics

RPS v1 uses these rules consistently:

- `match_text` is anchored at scalar offset zero.
- `full_match_text` is anchored at zero and requires end-of-subject.
- `scan_text` chooses the earliest start position; alternatives at that position use declared order.
- Repetition is greedy within its declared bounds, but may give back input when required for the enclosing sequence to succeed.
- Zero-width matches are permitted for single-match operations. `scan_text` and `replace_all` must enforce forward progress after a zero-width result and may emit at most one zero-width match at the terminal position.
- Overlapping matches are not returned by default. An explicitly named future API may provide overlapping scans.
- Duplicate capture names on the same successful path are rejected unless the name is declared with `capture_each`.
- A capture name appearing in multiple alternatives must have the same declared shape on every successful branch, or the pattern is rejected during validation.
- No backreferences or arbitrary user callbacks execute inside a pattern in v1. A replacement callback runs only after a complete match has been selected.

These rules favor reproducible, inspectable behavior over historical compatibility quirks.

## 5. Text, Unicode and spans

- RPS text patterns operate on Unicode scalar values, not grapheme clusters and not raw UTF-8 bytes.
- Capture spans report scalar start/end offsets and corresponding UTF-8 byte offsets.
- Byte-oriented protocol parsing uses an explicit `Bytes` API and cannot reinterpret malformed UTF-8 as text implicitly.
- Matching is exact by default. Unicode normalization and case folding are explicit transformations; the matcher does not silently normalize, fold case or rewrite line endings.
- A span always refers to the original immutable subject. Replacement output has its own value and does not mutate the source.
- Pattern literals and capture names carry source-map spans for diagnostics and IDE navigation.

## 6. Pattern IR and execution

The parser should lower constructor calls into a versioned, typed `PatternIR`. Each node contains an opcode, bounded child references, source span and only the payload required by that opcode. Suggested v1 opcodes:

`LITERAL`, `ANY_OF`, `NOT_ANY_OF`, `SPAN`, `BREAK_BEFORE`, `LENGTH`, `REMAINDER`, `ARBITRARY`, `REPEAT`, `SEQUENCE`, `CHOICE`, `OPTIONAL`, `CAPTURE`, `CAPTURE_EACH`, `LOOKAHEAD`, `END`.

The verifier must reject unknown opcodes, invalid child indices, cycles, invalid bounds, duplicate/conflicting capture layouts, oversized literals, invalid scalar sets and patterns exceeding nesting or node-count limits.

The first engine should be a bounded pattern VM using a Thompson-style state machine for the regular core and explicit capture registers. It must not inherit catastrophic exponential behavior from a naive recursive backtracking implementation. If an operation cannot be compiled to the bounded core, it must be rejected with a source-located diagnostic rather than silently falling back to an unbounded engine.

### Resource limits

RPS must expose limits through the existing runtime execution policy, not through an unbounded per-pattern escape hatch:

- maximum pattern nodes and nesting depth;
- maximum subject text length;
- maximum matching steps per operation;
- maximum scan result count;
- maximum total capture bytes;
- maximum replacement output length;
- maximum table entries and key/value storage.

Quota exhaustion returns a deterministic runtime error with the pattern source span and the exhausted limit. It must not return a partial result as if it were complete.

## 7. Tables: the useful SNOBOL data idea

SNOBOL4's associative `TABLE` is useful for text indexing, token counts, symbol dictionaries and grouping. Reaper should introduce a bounded, typed `Table<K, V>` value, separate from positional lists.

Proposed operations:

- `table_new(capacity)`
- `table_get(table, key)` → `Option<V>`
- `table_get_or(table, key, fallback)` → `V`
- `table_set(table, key, value)` → updated table
- `table_remove(table, key)` → updated table
- `table_has(table, key)` → `Bool`
- `table_keys(table)` → bounded list in deterministic insertion order
- `table_len(table)` → `Int`

The update operations return the updated value, making state changes visible through Reaper's `change`:

```reaper
vary counts := table_new(4096)
change counts := table_set(
    counts,
    "warning",
    table_get_or(counts, "warning", 0) + 1
)
```

The table must enforce its declared capacity, stable equality and hashing, deterministic iteration, and explicit missing-key behavior. The initial implementation should not support user-defined hash callbacks or keys whose hash changes while stored.

## 8. Dynamic values without dynamic surprises

SNOBOL4's dynamic data model is an influence, not a reason to weaken Reaper's type and effect contracts. Text-processing boundaries may need to hold values whose type is known only after parsing. RPS therefore expects an explicit tagged `Value` sum type and checked operations such as `value_kind`, `is_text`, `parse_i64` and `parse_bool`.

- A `Value` carries a stable tag and payload.
- Conversion is explicit and may fail.
- Unknown host values remain behind a validated boundary.
- No implicit creation of variables, global assignment from captures or silent coercion is allowed.
- Static analysis should refine a value after a successful type test where the control-flow branch makes the refinement sound.

## 9. Control flow: keep labels out of the core

SNOBOL4's success/failure labels are expressive but mix pattern matching, mutation and control transfer. Reaper should retain structured `when`, `otherwise`, `loop while` and function results. The match result chooses a branch explicitly; pattern evaluation itself never jumps to a label.

For parsers that require many states, a later state-machine abstraction may provide named states and declared transitions. It must validate reachable states, terminal states and transition bounds. Unrestricted `GOTO`, implicit fall-through and hidden retry loops are out of scope.

## 10. Diagnostics

Reserve a dedicated diagnostic family before implementation:

Proposed IDs in the existing Reaper diagnostic family (not registered or active yet):

- `RPR-E0200` — invalid pattern constructor or argument;
- `RPR-E0201` — invalid or duplicate capture declaration;
- `RPR-E0202` — incompatible capture layout across alternatives;
- `RPR-E0203` — invalid repetition bounds or zero-progress repetition;
- `RPR-E0204` — unsupported pattern feature;
- `RPR-E0205` — pattern, subject, scan or capture quota exceeded;
- `RPR-E0206` — invalid Unicode/byte boundary;
- `RPR-E0207` — invalid replacement or missing capture;
- `RPR-E0210` — table capacity, key or value contract violation.

Registration in `docs/errors/DIAGNOSTICS.md`, CLI explanation support and LSP publication are implementation gates. These proposed IDs must not be emitted by current builds.

Diagnostics must preserve file, line, column, source span and related capture/constructor locations. Error wording is stable enough for tests, but tools should key off diagnostic IDs rather than parsing prose.

## 11. Implementation sequence and acceptance gates

| Phase | Deliverable | Exit condition |
|---|---|---|
| RPS-0 | Finalize grammar/API, PatternIR schema, quotas and diagnostics | Semantic review; no current-main behavior claimed |
| RPS-1 | Reference-runtime pattern values and bounded matcher | Unit tests for each opcode, captures, Unicode, limits and deterministic selection |
| RPS-2 | Bytecode lowering and VM execution | Differential tests show reference/VM parity |
| RPS-3 | Conservative type analysis and LSP support | Capture types, missing captures and invalid patterns have source-located diagnostics |
| RPS-4 | Native C17 subset | Same golden vectors and diagnostics; no fallback hidden behind native mode |
| RPS-5 | Bounded tables and text transducers | Capacity, deterministic iteration and transformation tests |
| RPS-6 | Formatter, docs and conformance corpus | Formatter round-trips; all examples classified as executable, planned or intentionally invalid |

Minimum tests include empty input, exact and prefix matches, failed alternatives after partial captures, nested sequences, Unicode combining marks, non-ASCII delimiters, malformed UTF-8 on the byte API, zero-width scan progress, replacement expansion limits, repeated captures, table capacity, hash collisions, deterministic iteration, deeply nested patterns and adversarial near-matches.

The same golden corpus must run against every backend that claims RPS support. Native C17 parity is not inferred from reference-runtime success.

## 12. Explicit exclusions

RPS v1 does not claim full SNOBOL4 compatibility and does not add:

- SNOBOL4 source parsing, label syntax, `:S(...)` / `:F(...)` transfers or implicit subject assignment;
- implicit local/global variable creation;
- host I/O, network access, clock access or environment-dependent pattern behavior;
- arbitrary code execution during matching;
- regex backreferences, recursive patterns or unbounded backtracking;
- unbounded tables, implicit insertion on read or unstable key hashing;
- automatic Unicode normalization or case folding.

These may be evaluated independently only with a written semantic contract, resource model, security review and backend conformance tests.

## 13. Reference material

The design draws on documented SNOBOL4 pattern concepts, not on copied implementation code:

- [CSNOBOL4 built-in function and pattern reference](https://www.regressive.org/snobol4/csnobol4/2.0/doc/snobol4func.1.html) — `ANY`, `ARBNO`, `BREAK`, `BREAKX` and related functions.
- [University of Arizona: SNOBOL4 pattern-matching summary](https://www2.cs.arizona.edu/classes/cs372/spring23/snobol4.pdf) — subject/pattern/replacement form, captures and control keywords.
- [University of Arizona: pattern-matching notation](https://www2.cs.arizona.edu/icon/ftp/doc/tr78_4.pdf) — definitions of `ANY`, `BREAK`, `SPAN`, `P . V` and `ARBNO`.

The references document SNOBOL4 and related pattern systems. RPS semantics above are Reaper-specific design decisions.
