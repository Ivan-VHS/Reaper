# Reaper expression bytecode VM v1

**Contract:** `reaper.bytecode-vm/expression-v1`  
**Source compiler/verifier:** `selfhost/bytecode.rpr`  
**Reaper VM:** `selfhost/bytecode_vm.rpr`  
**Conformance:** `selfhost/bytecode_vm_tests.rpr`  
**Status:** implemented bounded expression execution slice; general VM remains partial.

## Execution contract

The VM accepts a `REAPER_BC` version 1 module, verifies it before dispatch, selects one named function, checks call arity and validates caller-owned arguments represented as:

`["VM_VALUE_V1", type_name, payload]`

The current value set is `i64`, `u64`, `bool`, `string` and `unit`. Integer values are checked against their declared 64-bit domains; VM strings are bounded to 1,000,000 characters. Arithmetic overflow and unsigned underflow return diagnostics rather than wrapping. Signed `//` and `%` follow the Reaper floor-based rule. Exponentiation has a bounded exponent to keep execution finite.

The verified v1 instruction set is:

| Instruction | Meaning |
|---|---|
| `PUSH_CONST type payload` | Push a typed constant |
| `PUSH_ARG index` | Copy a typed call argument |
| `UNARY operator` | Apply integer sign or boolean negation |
| `BINARY operator` | Apply typed arithmetic, comparison or string concatenation |
| `RETURN` | Return the single stack value |

Execution is bounded by code length, argument count, and maximum operand-stack depth. The verifier enforces the same v1 admission ceilings as the VM: no more than 65,536 instructions and 128 parameters per function. The VM performs no host I/O, filesystem, process, network, FFI or device access.

## Deliberate exclusions

This is not yet the general Reaper VM. Version 1 has no control-flow branches, loops, function calls, recursion, closures, module linking, heap objects, collections, resource scopes, effectful host calls, cancellation, async scheduling or debug/source-map events.

Floating point and plain `/` are not in this bytecode profile. Short-circuit `and/or` and the pipeline operator `::` are rejected because v1 has no control-flow/lazy evaluation instructions. The compiler must not lower them into eager operations.

## Conformance

The Reaper-authored test program covers:

- arithmetic precedence and parameter passing;
- string concatenation, boolean literals/negation and boolean comparison;
- `INT64_MIN` literal lowering and `UINT64_MAX` representation;
- floor division and modulo for negative values;
- invalid typed arguments, division by zero, signed overflow and unsigned underflow;
- rejection of untyped division, floating-point literals, eager `and/or`, `::`, malformed opcodes and unknown function names.

The dedicated workflow executes the same fixture through the tree-walk reference runtime and the existing bytecode VM. This verifies the Reaper-authored expression VM under both source execution engines; it does not establish a Python-free bootstrap or full language/backend parity.


## Envelope and nested-record validation

The v1 verifier validates the outer module as a three-field list with the exact `REAPER_BC` magic, an integral numeric version equal to 1, and a list-valued function table. It validates each function, parameter and instruction container before reading nested fields. Opcode tags, function names, parameter names, parameter indices and typed operator names are checked before use.

The conformance fixture additionally rejects scalar/truncated module envelopes, wrong magic, text/fractional/unknown versions, non-list function tables, scalar function records, malformed parameter tables and records, scalar instruction streams, non-list instructions and non-text opcode tags. The VM entry point is checked against scalar and unsupported-version modules as well.

The format remains an in-memory structured v1 contract, not a serialized binary container: this increment does not add a file encoder/decoder, cryptographic digest, checksum, canonical byte layout or cross-process loader. Versioning guards are implemented for the structured module representation only.


The verifier and executor now share the same function admission limits (65,536 instructions and 128 parameters). The conformance fixture checks that a 128-parameter function is accepted and that a 129-parameter function is rejected during verification rather than deferred until VM dispatch.
