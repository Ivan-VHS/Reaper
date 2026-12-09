# Backend Structural Markers v1

**Contract:** reaper.backend-structural-markers.v1  
**Status:** specified; not accepted by the current .rpr parser  
**Canonical owner:** Reaper

This contract gives three punctuation markers distinct context-sensitive backend roles. It does not create a second semantic language. Each marker must normalize into the canonical typed AST/IR shared by Reaper frontends.

## 1. Marker - : backend binding

A single hyphen is a backend-binding separator only as a suffix in a function declaration header.

Example:

```reaper
craft transform(samples) - backend.native {
    yield samples
}
```

The suffix attaches one logical function to one registered backend implementation target. The same logical function may have separate implementations for different targets, but duplicate bindings for the same target are errors. All target-specific implementations must satisfy the same canonical parameter, result, effect, ownership and calling-convention contract. A selected build target must use its exact matching implementation. Missing bindings are errors; the compiler must not silently fall back to another backend.

The backend ID must resolve through a project/backend target registry. The example target name is illustrative and does not register a backend by itself. The frontend emits a typed BACKEND_BINDING descriptor containing the logical symbol, target ID, canonical signature identity and source span. Target and ABI checks happen before code generation.

Outside this declaration-header context, the existing subtraction and unary-negation meanings of - remain unchanged.

## 2. Marker : : aggregate and cluster constructor

A leading colon immediately before a collection delimiter introduces a statically shaped, backend-aware aggregate.

Sequence example:

```reaper
make coordinates := :[x, y, z]
make stages := :[decode, normalize, encode]
```

Named-cluster example:

```reaper
make endpoint := :{
    input: source,
    output: destination
}
```

The form :[...] is an ordered sequence aggregate. Its order and arity are part of its shape. Type checking may resolve compatible homogeneous elements to a fixed array, heterogeneous elements to a tuple, or derive a borrowed slice only under an explicit lifetime contract.

The form :{...} is a named record/cluster. Field names must be statically known and unique. Source order is preserved as provenance; actual target layout follows a declared type/layout contract, never an undocumented backend guess.

The frontend emits a typed AGGREGATE_LAYOUT descriptor containing aggregate kind, member type identities, arity or field names, ownership/lifetime mode and source span. Before lowering, the backend verifies size arithmetic, alignment, offsets, element compatibility and resource limits. Runtime-sized storage requires an explicit bounded allocator/arena; it must not become a variable-length automatic array.

Ordinary [...] lists and {...} maps retain their existing dynamic collection semantics. Existing parameter/variable type annotations and map key/value separators retain their existing colon meaning. The new constructor meaning applies only in expression-prefix position directly before [ or {.

## 3. Marker -- : class-composition stack prefix

Two consecutive hyphens form a dedicated class-stack prefix before a bracketed sequence of statically resolved class descriptors.

Example:

```reaper
make renderer_stack := --[
    RendererBase,
    GpuRendererLayer,
    DiagnosticsLayer
]
```

The expression denotes an immutable class-composition descriptor, not an instantiated object and not the runtime call stack. Entries are ordered from base class to outer composition layers. The rightmost layer has the highest method-dispatch precedence, but a conflict is accepted only when the class descriptors declare a compatible composition/override policy.

Every class reference must resolve statically. Repeated identities, unresolved symbols, incompatible object layouts, cyclic composition and undeclared method conflicts are errors. This is a linear deterministic composition chain; it does not imply unrestricted multiple inheritance, dynamic class loading or arbitrary runtime injection.

The frontend emits a typed CLASS_STACK descriptor containing the base type, ordered layer identities, resolved dispatch order, layout constraints and source span. A backend may lower it to verified class metadata and dispatch tables. It may not reconstruct the meaning from raw punctuation during code emission.

The prefix is not a decrement operator, shell option, comment marker or double application of unary negation.

## 4. Shared backend contract

All markers use the same compilation path:

```text
source + selected grammar profile
  -> position-aware lexer
  -> parser and surface AST
  -> canonical typed AST
  -> name, type, effect, ownership and layout checks
  -> canonical typed IR
  -> IR verification
  -> selected backend lowering
  -> target artifact and source map
```

| Marker | Canonical descriptor | Backend responsibility |
|---|---|---|
| - | BACKEND_BINDING | Target selection, signature/ABI validation, implementation identity |
| : | AGGREGATE_LAYOUT | Array/tuple/record layout, size, alignment, ownership and bounded storage |
| -- | CLASS_STACK | Static class composition, layout compatibility and deterministic dispatch tables |

No backend may receive a raw marker and reinterpret it privately. The reference interpreter and bytecode VM must reject these constructs until their shared typed semantics are implemented; they must not approximate native target binding or static layout with dynamic host-language behavior. Markers do not grant filesystem, process, network, FFI, MMIO or privileged execution capabilities.

## 5. Compatibility

- The existing subtraction and unary-negation grammar remains unchanged.
- The existing :: operator remains Reaper's sole canonical flow/pipeline operator.
- Existing :=, type annotations, generic trait bounds and map separators retain their established roles.
- Existing list and map literals retain their current meaning.
- The two-character -- token must be introduced through a versioned grammar/profile gate. One frontend must not split it into two unary-minus tokens while another treats it as a class-stack prefix.
- The implemented grammar profile v1 does not accept these productions. No executable source should use them before parser and backend conformance gates pass.

## 6. Promotion gates

These markers remain specified-only until all applicable gates pass: versioned grammar/profile selection; lexer/parser positive, negative, malformed-input and source-span tests; deterministic AST/typed-IR fixtures; backend target and ABI validation; aggregate typing, layout, alignment, overflow, ownership and lifetime checks; class resolution, composition order, conflict and cycle checks; verifier support; reference/VM/native differential tests; and synchronized IDE/LSP diagnostics.

A specification, token-catalog entry or lexer recognition is not implementation evidence.
