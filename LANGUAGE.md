# Reaper language — quick reference

**Normative specification:** [Reaper Language Canon v1](docs/LANGUAGE_CANON.md)  
**Machine-readable contract:** [language/language-canon.v1.json](language/language-canon.v1.json)

Reaper is one language with one semantic core. The canonical source extension is `.rpr`; the canonical flow operator is `::`. The Russian МОСТ layer supplies exact aliases for the same Reaper tokens and does not create a second grammar.

## Core syntax

| Syntax | Meaning |
|---|---|
| `craft name(args) { ... }` | Function |
| `make name := value` | Immutable binding |
| `vary name := value` | Mutable binding |
| `change name := value` | Reassignment |
| `yield value` | Function result |
| `emit value` | Explicit output |
| `when condition { ... } otherwise { ... }` | Conditional |
| `each item in values { ... }` | Iteration |
| `loop while condition { ... }` | Bounded loop |
| `value :: operation(args)` | Pass value as the first argument |

```reaper
craft double(x) {
    yield x * 2
}

make total := [1, 2, 3] :: map(double) :: sum()
emit "total = " ++ text(total)
```

## Operator order

From lowest to highest: `::`, `or`, `and`, comparisons, `++`, `+ -`, `* / // %`, `**`. Exponentiation is right-associative; the other binary operators are left-associative. The word forms `and` and `or` are canonical.

`|>` and `~>` are not pipeline aliases. `->` is not a pipeline operator. C17 lexer/parser recognition of additional spellings does not make those spellings part of the reference language.

## МОСТ

The alias registry contains 54 exact Russian mappings: 21 runtime-supported aliases and 33 lexically reserved aliases. Reserved aliases do not imply parser or runtime support. No stemming, inflection guessing or synonym resolution is performed. See [МОСТ implementation status](docs/MOST_IMPLEMENTATION_STATUS.md) and [alias registry](language/most_keyword_aliases.json).

## Implementation boundary

Lists, `each`, collection pipelines, closures, modules, decimals, `nothing`, dynamic dispatch, async/effects, and arbitrary FFI are deliberately outside this first native slice. The Python runtime remains authoritative for those constructs. The C17 MMIO adapter validates descriptors and capability grants through a host-supplied bus; it does not map physical memory. QCS remains a separate validation frontend. See [Native AOT Compiler](docs/NATIVE_COMPILER.md) and [Hardware Language](docs/HARDWARE_LANGUAGE.md).

## System Runtime bridge

Interpreted `.rpr` programs can call the capability-gated System Runtime through the explicit `ffi_open` / `ffi_bind` bridge. The trusted host must attach a provider to the current execution thread before the program starts. Without an attachment or the required capability, the request fails closed.

See [the ABI and bridge contract](docs/SYSTEM_RUNTIME_ABI_V1.md) and [the Reaper example](examples/system_runtime.rpr). This path requires `--allow-native-ffi` and an absolute library path. The scalar AOT backend does not yet lower FFI, and this bridge does not by itself implement DuckOS system calls.
