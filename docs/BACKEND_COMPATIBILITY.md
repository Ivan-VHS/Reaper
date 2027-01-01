# Reaper backend compatibility matrix

Snapshot: 24 December 2026.

This matrix distinguishes parsing, reference execution, VM bridge execution and native code generation. Front-end acceptance or an intermediate representation node does not imply support in every backend.

## Feature matrix

| Capability | Python tree-walk | Bytecode VM | Native C17 / DABI64 |
|---|---|---|---|
| Bindings, mutation and scalar expressions | Supported within runtime limits | Supported | Bounded scalar subset; fixed-width scalar C17 AOT subset is documented separately |
| Direct craft functions | Supported | Supported | Direct scalar i64 calls in the DABI64 machine-code subset |
| when / otherwise and loop while | Supported | Supported | Supported in the DABI64 machine-code subset |
| each, lists, indexing and dynamic calls | Supported within runtime limits | Supported through canonical IR/VM | Parsed or represented by earlier native IR stages, but rejected by current DABI64 machine-code lowering |
| :: flow composition | Supported | Supported | Supported for direct scalar calls; left-hand value is passed as argument zero |
| match / case and boolean guards | Supported | Supported through the verified EXEC_AST reference-AST bridge | Not supported by current native machine-code lowering |
| attempt / typed recover / catch-all / finally | Supported | Supported through the verified EXEC_AST reference-AST bridge | Not supported by current native machine-code lowering |
| Result / Option | Reference values and pattern tags exist; static enforcement remains partial | Same reference semantics through VM bridge | No complete source-level native parity |
| Text conversion and UTF-8 predicates | Supported by reference runtime | Supported by reference runtime | Hosted C17 compiler path has text(i64), text(bool), identity conversion and text-only contains/starts_with/ends_with; these are not part of the DABI64 machine-code subset |
| Async / await and structured concurrency | Not shipped as a complete task model | Not shipped as a complete task model | Not shipped |

## VM bridge contract

The canonical IR lowerer emits EXEC_AST for complex statements including match, attempt, throw and selected fallback forms. The IR verifier and VM assembler must both register this opcode. The VM bridge delegates that node to the reference AST evaluator; it is an explicit compatibility bridge, not first-class typed control-flow lowering.

A bridge-backed feature is considered supported only when parity tests cover both the tree-walk and VM engines, including values, error kinds, source locations, cleanup behavior and resource limits. Unsupported instructions must fail verification rather than being silently skipped.

## Native boundary

The native implementation has several deliberately bounded paths:

- The hosted C17 compiler supports a scalar/control-flow source subset and a separate text conversion / UTF-8 predicate slice.
- The DABI64 machine-code path supports direct scalar i64 craft calls, checked arithmetic, when / otherwise, loop while and scalar :: calls.
- Fixed-width scalar bindings have a C17 lowering path, but aggregate layouts, ownership, general captures and a freestanding runtime remain outside that contract.
- Collections, each, indexing, dynamic calls, captured closures, strings and collection built-ins are not part of the current DABI64 machine-code lowering.

The native compiler is not yet a consumer of the same canonical Typed IR contract as the reference VM. Its HIR/MIR/LIR stages and ABI checks are distinct. See NATIVE_COMPILER.md for the implementation boundary.

## Acceptance gates

1. Add positive and negative source cases for each construct.
2. Run reference tree-walk and VM parity tests; for EXEC_AST nodes, compare direct AST evaluation with the bridge.
3. Add native support only with typed lowering, runtime/ABI behavior and failure semantics implemented.
4. Keep unsupported native forms as explicit compile-time errors.
5. Do not promote reserved aliases or parser helpers into implemented language features.
