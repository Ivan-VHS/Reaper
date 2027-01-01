# Reaper unified language architecture

**Normative language authority:** [Reaper Language Canon v1](LANGUAGE_CANON.md)  
**Machine-readable projection:** [language/language-canon.v1.json](../language/language-canon.v1.json)

This page summarizes the architecture. It does not define a competing grammar.

| Principle | Contract |
|---|---|
| One language | Reaper owns canonical syntax, semantics, value model and module contract |
| One semantic core | All supported surface profiles normalize to one canonical AST and semantic IR |
| МОСТ | Stable `.most` Russian source profile; 108 exact aliases (51 accepted by the current reference grammar, 57 reserved), Unicode identifiers; no morphology or synonym inference |\n| KA | Stable `.ka` Ukrainian source profile; 108 exact aliases (51 accepted by the current reference grammar, 57 reserved) and Unicode identifiers |
| Flow | `::` is the sole canonical pipeline operator |
| Mutability | Immutable by default; mutation is explicit |
| Effects | Host operations are explicit and capability-gated |
| Runtime | Resource and execution budgets are enforced by the selected runtime |
| Native target | C17 and future target backends must pass feature-by-feature conformance |

## Compiler boundary

`source → profile resolution → lexer → parser → canonical AST → semantic checks → canonical IR → verifier → runtime/backend`

A syntax profile may change spelling or provide a grammar adapter, but cannot change type rules, evaluation order, errors, module behavior, permissions, limits or ABI contracts. Profile selection is explicit; content-based grammar guessing is prohibited.

## Current implementation

- The Python reference lexer, parser, runtime and VM form the current broad compatibility baseline.
- МОСТ v1.0 has 102 exact aliases: 39 are accepted by the current reference grammar and 63 remain explicitly lexer-reserved.\n- KA v1.0 has 108 exact Ukrainian (51 runtime, 57 reserved) aliases, all supported by the current reference grammar.\n- Both profiles normalize into the same Reaper parser, AST, type rules, semantic IR and runtime; full native C17 compiler parity remains a separate feature gate.
- The native C17 lexer/parser is narrower than the full Reaper grammar; its current parser is expression-oriented.
- The native AOT path compiles a bounded scalar subset through generated C17 and a host compiler.
- QCS is a separate validation frontend, not a Reaper dialect.

The C17 frontend recognizes some spellings that the reference grammar does not currently accept. Those spellings are non-canonical until all language layers are updated and conformance tests prove the same meaning. In particular, a token catalog, lexer branch or architecture proposal is not evidence of an implemented language feature.

## Hardware boundary

The language may eventually express target-specific types and operations through versioned grammar, type/effect rules and target profiles. A source declaration cannot map physical memory, enter privilege, register an interrupt, allocate DMA memory or perform device I/O by itself. A trusted OS/driver/platform adapter owns those operations and validates the requested capabilities.

See [Hardware Language](HARDWARE_LANGUAGE.md), [Native Compiler](NATIVE_COMPILER.md), [Native IR execution](NATIVE_IR_EXECUTION.md) and [Implementation roadmap](IMPLEMENTATION_ROADMAP.md) for current evidence and remaining gates.


## Unified system surface

The shared Reaper source policy module is [\`stdlib/system_surface_v1.rpr\`](../stdlib/system_surface_v1.rpr). It supplies one operation catalogue and admission path for runtime/core, system services, DAK service providers, device providers and desktop integration. The Reaper-native fixture is [\`selfhost/system_surface_v1_tests.rpr\`](../selfhost/system_surface_v1_tests.rpr); the contract and non-claims are documented in [\`SYSTEM_SURFACE_POLICY_V1.md\`](SYSTEM_SURFACE_POLICY_V1.md).

This is a source-level contract validator, not a system-call dispatcher. It validates the request envelope, ABI/target match, monotonic deadline, transfer budget, declared coarse effects and host-issued capability list. DAK operations without a qualified provider are explicitly marked \`planned\` and fail with \`system.provider.not-ready\` even when a host grant is present. A native provider must repeat security-critical checks at the actual privilege boundary. Kernel operations remain behind DAK-owned providers and are not callable as raw instructions from ordinary Reaper code.

The tray model is also explicit: the current desktop ABI has a notification-post operation, while this increment only validates local tray-item state. Native tray icon/menu/command dispatch remains unsupported until the desktop host ABI and DAK/Mora provider implement it.
