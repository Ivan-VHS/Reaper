# Reaper Syntax v2 — Task 01: lexical forms and operators

**Status:** design proposal for the profile reaper.syntax/expressive-v2. This document does not claim that the current lexer or parser executes these forms.
**Compatibility rule:** the implemented v1 profile remains unchanged. A project must opt into v2 through an explicit compiler/profile setting; the compiler must never guess a grammar from source contents.

## Goal

Add a small set of high-value lexical forms that make ordinary code clearer without turning every domain word into a keyword. Each token has one canonical spelling, one precedence, one evaluation rule and one typed-IR lowering.

## Three required deliverables

1. **Token contract.** Add maximal-munch tokenization, exact source spans, malformed-token diagnostics and lexer golden tests.
2. **Operator contract.** Add a precedence table and explicit operand/result/effect rules. No operator may be accepted merely because it exists in the token catalogue.
3. **Frontend parity.** Align the Python reference lexer, Reaper-authored bootstrap lexer, native C17 lexer, formatter, LSP and conformance fixtures before declaring the feature implemented.

## Candidate token set

| Token | Form | Meaning | Context |
|---|---|---|---|
| => | arm separator | Separates a pattern/parameter list from its body | match arm and lambda only |
| ?. | safe member access | Reads a member only when the receiver is present | postfix expression |
| ?? | option fallback | Lazily evaluates a fallback for an empty Option | infix expression |
| ... | spread | Expands a bounded iterable or map into an aggregate/call | aggregate and call argument |
| ..= | inclusive range | Builds a range including the upper endpoint | range expression and pattern |
| ..< | exclusive range | Builds a range excluding the upper endpoint | range expression and pattern |
| . | member access | Reads a declared field or permitted map key | postfix expression |

The lexer must use longest-match ordering: ... before ..=, ..= before .., and ?. / ?? / => before their one-character prefixes. An incomplete or unsupported sequence must produce one precise lexical diagnostic, not a shorter valid token followed by confusing leftovers.

The existing :: operator remains the canonical first-argument data-flow operator. It is not renamed, repurposed as namespace access or shadowed by -> or |> in the canonical profile. Existing .. behavior is preserved in v1. The v2 range operators use the explicit ..= and ..< spellings.

## Operator semantics

### Safe member access: receiver?.member

- Evaluate receiver exactly once.
- If receiver is Option.None/nothing, return Option.None without evaluating a later member operation.
- If receiver is Option.Some(value), read the member from value and wrap the result as Option.Some.
- If the member does not exist, report the normal member-resolution error; safe access is not a catch-all.
- It never suppresses arbitrary runtime errors or host effects.

### Option fallback: option ?? fallback

- The left operand must have Option type.
- Evaluate the left operand exactly once.
- For Some(value), return value and do not evaluate fallback.
- For None, evaluate fallback exactly once and return it.
- A Result error, thrown exception, false, zero and empty text are not None.

### Range operators

- start ..< end is half-open: start included, end excluded.
- start ..= end is closed: both endpoints are included when the range is non-empty.
- Both operands must be compatible ordered integers for the initial implementation.
- Step direction is inferred from the endpoints; equal endpoints produce one item for ..= and zero items for ..<.
- Range construction is lazy; collection materialization must obey the runtime collection limit.
- Overflow during iteration is a deterministic error, not wraparound.
- Floating-point ranges are deliberately excluded from the first v2 contract.

### Spread: ...value

- In list/tuple context, value must be an iterable accepted by the target aggregate.
- In map context, value must be a map with compatible key/value types.
- In call context, expansion follows the callee's declared positional/named parameter contract.
- Evaluation is left-to-right and each spread expression is evaluated once.
- Expansion must check the collection/argument limit before committing the aggregate.
- A spread never performs implicit string-to-sequence conversion.

### Member access: value.member

- Resolve statically for declared record/struct fields.
- Dynamic map access is permitted only where the type contract declares a text-keyed map.
- Missing dynamic keys produce the documented Option result or diagnostic; they are not silently converted to default values.
- Member lookup is not property execution: computed properties must be explicit functions.

### Arm separator: =>

- Legal only in grammar productions that explicitly admit an arm body.
- It is not a general assignment operator and does not create a second pipeline form.
- A match arm body may be an expression or a block.
- A lambda body is an expression in the first v2 slice; block lambdas may follow only with explicit return/yield semantics.

## Precedence candidate

Higher values bind more tightly. Calls, indexing and member access are postfix forms.

| Level | Operators/forms | Associativity |
|---:|---|---|
| 1 | :: | left |
| 2 | ?? | right |
| 3 | or | left |
| 4 | and | left |
| 5 | == != < <= > >= | non-chainable by default |
| 6 | ..< ..= | non-associative |
| 7 | ++ | left |
| 8 | + - | left |
| 9 | * / // % | left |
| 10 | ** | right |
| 11 | prefix not - | prefix; preserve the v1 binding rule |
| 12 | call, index, slice, ., ?. | postfix |

The compiler must reject ambiguous chained comparisons such as a < b < c until a separate comparison-chain contract is approved. Parentheses may make the intended grouping explicit.

## Named arguments

V2 may accept name: expression inside call parentheses only. Positional arguments must precede named arguments; a parameter may be supplied once; unknown names and missing required parameters are errors. The colon form is not a general assignment operator and does not change map-literal syntax.

Example:

~~~reaper
craft clamp(value, low, high) {
    when value < low { yield low }
    when value > high { yield high }
    yield value
}

make safe_value := clamp(value: sensor_reading, low: 0, high: 100)
~~~

## Required diagnostics

- RPR-SYN-V2-001: token only reserved, not valid in the current profile.
- RPR-SYN-V2-002: invalid range endpoint or step.
- RPR-SYN-V2-003: spread applied to a non-iterable/non-map value.
- RPR-SYN-V2-004: duplicate or unknown named argument.
- RPR-SYN-V2-005: operator operands have incompatible types.
- RPR-SYN-V2-006: range/aggregate expansion exceeds configured limits.

## Acceptance gates

- Golden tests cover every token, prefix collision, malformed prefix and Unicode-adjacent source span.
- Tests prove lazy evaluation of the right operand of ??.
- Tests prove ?. evaluates its receiver once and does not swallow unrelated errors.
- Range tests cover empty, singleton, ascending, descending, endpoint and overflow cases.
- Spread tests cover order, one-time evaluation, duplicates and resource limits.
- Python, self-hosted and native lexers produce identical canonical token kinds and UTF-8 byte spans.
- No v1 source changes meaning under the v2 work.
