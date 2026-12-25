# Void-Script Integration into Reaper v1

**Contract:** `reaper.void-bridge/v1`  
**Status:** architecture proposal; no new operator in this document is declared executable  
**Canonical source language:** Reaper `.rpr`  
**Backend authority:** verified Reaper IR and the Reaper-owned backend contracts  
**Mechanism boundary:** Pytyliki and explicitly trusted platform adapters

## 1. Decision

Void-Script (VS) is adopted as a source of compact systems-language ideas, not as a second language, parser, runtime or backend.

Reaper remains the only canonical source language. Existing `.rpr` programs retain their current meaning. The established grammar spine remains:

- `craft`, `make`, `vary`, `change`, `yield`, `emit`;
- `when` / `otherwise`, `each`, `loop while`;
- `::` as the canonical first-argument data-flow operator;
- named types, explicit effects, lexical scopes and host-issued capabilities.

This proposal introduces a **symbolic systems-operator profile** in stages. It does not activate every token in the original VS catalogue. A token is executable only after the lexer, parser, semantic analysis, canonical IR, verifier, VM/native backend, diagnostics, editor tooling and conformance corpus agree on its contract.

## 2. Symbol disposition

| VS token or family | Reaper decision | Semantic boundary |
|---|---|---|
| `+`, `-`, `*`, `/`, `%` | Retain existing Reaper operators | Existing arithmetic semantics remain authoritative. |
| `&`, `|`, `^` | Adopt in the systems-operator profile | Fixed-width integer bitwise AND, OR and XOR only. They are not borrow, set-union or type-union syntax. |
| `~` | Adopt in the systems-operator profile | Fixed-width integer bitwise complement only. |
| `<<`, `>>` | Adopt in the systems-operator profile | Width-aware shifts. Signed right shift is arithmetic; unsigned right shift is logical. |
| `??` | Adopt as Option coalescing after frontend parity | `Option<T> ?? T` returns the contained value or lazily evaluates the fallback. |
| `!` | Unary boolean negation only, spelled canonically as `not` | It is not an exit, panic or force-execution operator. |
| `and`, `or` | Retain current Reaper spellings | Existing operand-valued short-circuit semantics remain unchanged. |
| `&&`, `||` | Do not adopt as aliases | They would compete with the existing logical contract and risk being mistaken for a pipeline. |
| `::` | Retain as the sole canonical pipeline operator | The left value is passed once as the first argument to the operation on the right. |
| `:=`, `:` | Retain current binding and grammar roles | No new label or implicit scope behavior. |
| `$`, `$??` | Do not adopt as raw dereference syntax | Memory access must use typed references or explicit memory intrinsics with region, bounds, effects and capability checks. |
| `@`, `@@`, `\\`, `\\\\` | Do not adopt as address, ambient-global or root-escape operators | Reaper does not expose arbitrary numeric addresses, ambient global mutation or privilege escalation through punctuation. |
| `:'` | Do not adopt as a character-pointer form | Character values and byte slices must remain distinct typed values; raw pointers require an explicit memory contract. |
| `Z`, `V`, `U`, `A` | Do not introduce as one-letter type markers | Use named types such as `unit`, `Option<T>`, `Result<T, E>`, `Array<T>`, `Slice<T>` and a future `Vector<T, N>` where supported. |
| `)=`, `)! `, `)-`, ` )@@`, ` )\\\\` and related close-paren sequences | Reject as control-flow syntax | Reaper keeps explicit blocks, `yield`, `when` / `otherwise` and explicit effect-bearing calls. |
| `A&`, `:(-`, `)&&` and composed VS patterns | Do not add as compound lexer tokens | Express their meaning through typed collection/reference/vector operations and ordinary Reaper control flow. |

The key rule is **one spelling, one meaning, one lowering**. A visual combination does not become a semantic primitive merely because it appears in the source catalogue.

## 3. Proposed operator grammar

The following is the target precedence profile for a future grammar revision. It is **not** the currently implemented `reaper.syntax/implemented-v1` grammar.

Higher numbers bind more tightly.

| Precedence | Operators | Associativity | Operand contract |
|---:|---|---|---|
| 1 | `::` | left | Existing Reaper data flow |
| 2 | `??` | right | `Option<T> ?? T -> T`; fallback is lazy |
| 3 | `or` | left | Existing Reaper short-circuit operator |
| 4 | `and` | left | Existing Reaper short-circuit operator |
| 5 | `|` | left | Same-width, same-signedness integer operands |
| 6 | `^` | left | Same-width, same-signedness integer operands |
| 7 | `&` | left | Same-width, same-signedness integer operands |
| 8 | `== != < <= > >=` | left | Existing typed comparison rules |
| 9 | `++` | left | Existing concatenation rules |
| 10 | `+ -` | left | Existing arithmetic rules |
| 11 | `<< >>` | left | Integer value and integer shift count |
| 12 | `* / // %` | left | Existing arithmetic rules |
| 13 | `**` | right | Existing exponentiation rules |

Prefix operators in the profile are `not`, `-` and `~`. The symbolic `!` spelling may be accepted as an exact lexer alias for boolean negation only after all frontends agree; canonical formatting emits `not`.

### 3.1 Integer laws

Bitwise operations require operands with exactly the same integer width and signedness. No implicit widening, signedness conversion or fallback to floating-point arithmetic is permitted.

- `a & b`, `a | b` and `a ^ b` return the same integer type as their operands.
- `~a` complements exactly the bits of the operand's declared width.
- `a << n` shifts the finite-width bit pattern left and discards bits shifted beyond the width.
- `a >> n` is arithmetic for signed integers and logical for unsigned integers.
- A shift count less than zero or greater than or equal to the operand width is a defined runtime failure and a compile-time diagnostic when statically known.
- Constant folding must produce the same result or diagnostic as VM and native execution.

The compiler must not use the host C compiler's undefined or implementation-defined shift behavior as the language specification.

### 3.2 Option coalescing

`left ?? fallback` is defined only when `left` has type `Option<T>` and `fallback` has type `T`. It yields the contained `T` when `left` is present. It evaluates `fallback` exactly once and only when `left` is empty.

This is not a generic null test and does not treat arbitrary invalid pointers, zero integers, empty strings or uninitialized storage as absence. The existing `nothing` value is not a substitute for a validated `Option<T>` payload at a typed systems boundary.

## 4. Source-level examples

The following examples illustrate the **target syntax** and must not be described as executable against the current parser until the implementation gates in section 8 pass.

### 4.1 Bit-mask composition

```reaper
make visible := sample & 255
make toggled := visible ^ flags
make routed := toggled | reserved
make lane := routed << lane_shift
```

### 4.2 Lazy Option fallback

```reaper
make mapped_value := maybe_value ?? load_default()
```

`load_default()` is not called when `maybe_value` contains a value.

### 4.3 Memory access stays explicit

The VS spelling `$address` is not translated into an unguarded machine load. A future Reaper memory API must take a typed region or reference and an offset, validate the access width and alignment, and declare the appropriate effects.

Illustrative API shape:

```reaper
make sample := memory_read_u32(region, offset)
memory_write_u32(region, offset, sample)
```

The names above are contract examples, not a claim that these built-ins currently exist. MMIO uses the checked hardware descriptor and trusted host adapter; ordinary references must obey the ownership and lifetime model.

## 5. Frontend contract

The implementation must update the Reaper-authored lexer and parser first-class, not just the C lexer or the token catalogue.

1. The lexer uses longest-match tokenization for `<<`, `>>` and `??`; single-character `&`, `|`, `^` and `~` remain distinct tokens.
2. The lexer preserves source spans and rejects malformed token boundaries deterministically.
3. The shared operator table is the only precedence and associativity authority.
4. The parser emits explicit AST operator nodes. It must not collapse bitwise operations into logical `AND` / `OR`.
5. The typed AST records the exact integer type for bitwise operations and `Option<T>` for coalescing.
6. `??` lowers as control flow, not eager evaluation of both operands.
7. Formatter, syntax highlighting, LSP semantic tokens, diagnostics and localized keyword aliases consume the same versioned metadata.

A reserved token or a token accepted by one frontend does not establish language support. In particular, the current C expression parser and the bootstrap Reaper parser must not disagree about whether `??` or any other symbol is executable.

## 6. Backend contract

### 6.1 Canonical lowering

The existing `reaper.ir.v1` record is immutable. This proposal does not append new opcodes to v1 or reinterpret its existing positional records.

The profile requires a versioned typed successor IR before these operators become backend features. That successor must carry, at minimum:

- source identity and canonical source spans;
- typed operands and result types;
- explicit effects and capability requirements;
- ownership/region facts for memory operations;
- basic-block terminators and verified control-flow joins;
- a stable mapping from source operator nodes to IR instructions.

Proposed pure scalar instructions:

| Source operation | Successor IR operation |
|---|---|
| `&` | `bit_and` |
| `|` | `bit_or` |
| `^` | `bit_xor` |
| `~` | `bit_not` |
| `<<` | `shift_left` |
| signed `>>` | `shift_right_arithmetic` |
| unsigned `>>` | `shift_right_logical` |
| `??` | typed Option test + branch + value merge |

A verifier must reject mismatched operand widths, invalid shift counts when statically determinable, malformed Option payloads, invalid branch targets, and any instruction whose effects exceed the function or module declaration.

### 6.2 Execution paths

- **Reaper-authored VM:** receives only verified typed IR or a verified successor bytecode form. The VM must preserve exact bit width, signedness, lazy fallback evaluation and deterministic error behavior.
- **Native backend:** consumes verified IR; it does not bypass semantic validation by lowering directly from tokens or untyped AST.
- **DABI64:** remains the public calling/wire boundary. Integer widths and vector layouts are explicit; host pointer width is never inferred from a source integer.
- **Pytyliki:** owns qualified target mechanisms such as SIMD kernels and processor-specific dispatch. Reaper owns source meaning, type/effect contracts, IR and verifier rules.
- **Trusted platform adapter:** owns privileged MMIO transactions, capability issuance and other host-authorized operations.

Scalar bitwise instructions can be selected by a target backend only after the integer contract is verified. Vector operations require a separate `Vector<T, N>` type contract and a verified target profile. SIMD selection must check CPU features, OS-enabled state and per-process availability before dispatch; a scalar fallback is legal only when it is semantically equivalent.

### 6.3 Memory and capability boundary

No punctuation operator can mint authority. Reaper source cannot turn an integer into an authorized physical address merely by prefixing `@`, nor can `$ptr` bypass lifetime validation.

A memory intrinsic must validate:

- pointer/reference provenance and owning region;
- access width, alignment and bounds;
- read/write permission and aliasing rules;
- memory ordering where the operation is atomic or device-facing;
- declared effects and a matching host-issued capability for privileged access.

MMIO and DMA remain routed through their existing typed contracts and Pytyliki/platform mechanism owners. Reaper does not perform arbitrary physical-memory dereferences.

## 7. Diagnostics and conformance obligations

The future implementation must provide stable diagnostics for at least these cases:

| Diagnostic family | Required condition |
|---|---|
| `RPR-E34xx` | Bitwise operator applied to a non-integer or mismatched integer types |
| `RPR-E35xx` | Invalid shift operand or statically invalid shift count |
| `RPR-E36xx` | `??` left operand is not `Option<T>` or fallback type is not `T` |
| `RPR-E37xx` | Memory access lacks region, lifetime, permission, effect or capability proof |
| `RPR-E38xx` | Vector operation lacks a valid shape or qualified target implementation |

These are reserved diagnostic families for the proposal, not currently registered error codes.

Required conformance cases include:

- positive and negative signed/unsigned bitwise operations at 8-, 16-, 32- and 64-bit widths;
- high-bit values, zero, all-ones masks and constant-folding parity;
- shift counts `0`, `width - 1`, `width`, negative values and oversized values;
- arithmetic versus logical right shift;
- `??` with present and empty Options, proving that fallback side effects occur zero or one times as specified;
- malformed token sequences and precedence/associativity golden tests;
- IR verifier rejection of type, effect, capability and control-flow violations;
- reference/VM/native differential tests for values, errors, evaluation order and observable effects.

## 8. Implementation gates

| Gate | Required work | Completion evidence |
|---|---|---|
| VSB-1 — Frontend | Add tokens and precedence to `selfhost/lexer_core.rpr`, `selfhost/operator_table.rpr` and `selfhost/program_parser_core.rpr`; harmonize the C lexer/parser and formatter/LSP metadata | Golden token/AST tests and grammar update |
| VSB-2 — Semantics | Add typed bitwise/shift rules and Option coalescing with lazy evaluation | Positive/negative typecheck and evaluation-order tests |
| VSB-3 — IR | Specify a successor to `reaper.ir.v1`; add verifier rules for typed operands, effects and control-flow joins | Schema validation, malformed-IR tests and verified lowering fixtures |
| VSB-4 — VM | Add verified bytecode/VM support without changing v1 semantics | VM conformance and deterministic failure tests |
| VSB-5 — Native | Lower verified IR through the DABI64 target backend | Differential tests and target-specific evidence |
| VSB-6 — Memory/vector | Add typed reference/region operations and `Vector<T, N>`; delegate qualified SIMD mechanisms to Pytyliki | Capability, ownership, ISA-dispatch and memory-safety evidence |

No gate is complete because a design document, token-catalog entry or isolated parser accepts the spelling. The feature maturity state advances only with end-to-end evidence.

## 9. Compatibility and non-goals

- Existing `.rpr` programs and the meaning of `::` remain unchanged.
- Existing `reaper.ir.v1` arrays remain unchanged.
- The current Python tree-walk runtime remains a compatibility implementation and differential oracle, not the language authority.
- The existing experimental C17 scalar AOT path is not promoted to the production backend or treated as the destination for this profile.
- The profile does not add arbitrary pointer arithmetic, ambient globals, raw physical addresses, hidden root transitions, textual macros or a second parser.
- The profile does not promise SIMD, MMIO, DMA, interrupt handling or native machine-code generation merely because a source-level operator exists.

## 10. Acceptance rule

A symbolic systems operator is part of Reaper only when its spelling, grammar, type rule, effect rule, canonical IR, verifier, execution path, diagnostics, tooling and conformance evidence all describe the same operation. Until then, it remains a proposal and must be labelled as such.
