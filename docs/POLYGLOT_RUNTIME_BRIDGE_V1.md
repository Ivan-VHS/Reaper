# Reaper Polyglot Runtime Bridge v1

**Module:** \`reaper_polyglot\`  
**Public ABI:** \`include/reaper/polyglot.h\`  
**Implementation:** \`modules/polyglot/src/polyglot.c\`  
**Tests:** \`modules/polyglot/tests/test_polyglot.c\`  
**Status:** bounded C17 adapter registry and dispatch boundary implemented; language-specific runtimes remain separately verified integrations.

## 1. Purpose and boundary

The bridge gives Reaper one stable native boundary for connecting independently implemented programming languages and query/runtime technologies. It does not combine their grammars, rewrite their semantics or claim that a compiler/runtime is bundled. An adapter owns the language-specific frontend/runtime mapping and declares the exact language ID, runtime ID, toolchain version and operations it implements.

The registry is open to new IDs. The core does not need a new source-language parser when an adapter for another language is added. Examples of possible IDs include \`csharp\`, \`sql\`, \`javascript\`, \`rust\` and \`swift\`; each remains unavailable for execution until a compatible adapter and runtime are installed and verified by the host.

This is a runtime-call and adapter-routing layer, not a universal semantic lowering implementation. Semantic import into VHS-IR still requires a language-specific frontend, semantics-preserving lowering, SourceMap and VHS-IR conformance. An opaque foreign artifact remains callable only through its separately reviewed adapter ABI.

## 2. ABI and lifecycle

The public ABI is versioned with \`REAPER_POLYGLOT_ABI_VERSION\`. Every public descriptor carries \`abi_version\` and \`struct_size\`. The host owns the fixed-capacity adapter array; initialization and registration allocate no memory.

1. Initialize \`ReaperPolyglotRegistryV1\` with a host-owned \`ReaperPolyglotPolicyV1\`.
2. Register exact \`(language_id, runtime_id)\` descriptors during single-threaded construction.
3. Give each adapter its explicit toolchain version, capability mask, verification level, callback and host context.
4. Seal the registry before publishing it to readers.
5. Dispatch with the exact language and runtime IDs. If a runtime is upgraded or another adapter is installed, build a new registry generation and publish it through the host's normal synchronization.

The bridge deliberately does not pick a runtime from PATH, resolve ambiguous runtime versions, load foreign native plugins or mutate the environment. A trusted host/plugin manager supplies registered callbacks. The registry is read-only after sealing; it contains no internal locks.

## 3. Operations and capability gates

| Operation | Adapter capability | Default posture |
|---|---|---|
| \`inspect\` | \`REAPER_POLYGLOT_CAP_INSPECT\` | Allowed only when host policy permits it |
| \`validate\` | \`REAPER_POLYGLOT_CAP_VALIDATE\` | Allowed only when host policy permits it |
| \`compile\` | \`REAPER_POLYGLOT_CAP_COMPILE\` | Requires a verified adapter and host authorization |
| \`execute\` | \`REAPER_POLYGLOT_CAP_EXECUTE\` | Requires a verified adapter and host authorization |
| \`call\` | \`REAPER_POLYGLOT_CAP_CALL\` | Requires a verified adapter and host authorization |

An \`INSPECT_ONLY\` adapter may advertise only inspection/validation capabilities. The host marks an adapter \`VERIFIED\` only after checking provenance/signature, exact runtime version and target compatibility, source mapping/diagnostics, supported-language subset, sandbox, budgets and positive/negative/boundary/differential conformance. The verification field is a host-issued admission decision; the C library does not independently authenticate a plugin or prove its sandbox.

The global policy capability mask and adapter capability mask must both grant an operation. \`compile\`, \`execute\` and \`call\` additionally require an opaque capability token accepted by the host-provided authorization callback. That callback receives the selected adapter and request so it can validate token provenance, operation, declared effects and budgets. Without a token or authorization callback, these operations fail closed.

## 4. Request/response contract

Each operation receives one bounded UTF-8 JSON object. \`call\` requests use the \`vhs.module-call.v1\` envelope defined by \`language-fabric/v1/module-call.schema.json\`; the Reaper host validates that schema before dispatch. Adapter-specific inspect/validate/compile/execute requests use their own versioned schemas. This C boundary validates JSON syntax, UTF-8, nesting depth, input/output size and resource-budget bounds; it does not replace operation-specific schema validation.

The response must be one bounded UTF-8 JSON object. Adapters preserve source identity, original byte spans, diagnostics, result types, ownership and declared effects in their versioned response contract. A malformed or oversized response is rejected and the public \`response_size\` remains zero.

The \`memory_budget_bytes\`, \`step_budget\` and \`wall_time_ms\` values are ceilings supplied to the adapter. The bridge checks their declared values against host policy and passes them through; an adapter/supervisor must enforce the actual runtime limits. The C library cannot safely pre-empt arbitrary in-process native callback code.

## 5. Security invariants

- Unknown language/runtime pairs return \`NOT_FOUND\`; unknown operations and unsupported capability requests fail explicitly.
- Foreign code is inspect-only until its adapter is verified and host policy grants the operation.
- No shell command construction, PATH probing, automatic install, runtime download or plugin loading is performed by this module.
- The authorization callback is the host authority for capability tokens and declared external effects.
- Request/response payloads are bounded to at most one MiB; JSON nesting is bounded to 64 levels.
- Adapter storage and all buffers are caller-owned; the bridge performs no heap allocation.
- A native adapter callback is trusted host code. This registry is not itself an OS sandbox; untrusted adapters must not be loaded into the process.
- The module must not be called from a hard-real-time audio callback, IRQ or other latency-critical path unless a separate adapter proves allocation-free, bounded, non-blocking behavior.

SQL adapters must use parameterized statements, read-only defaults and row/time budgets. JavaScript, C#, Rust and Swift adapters must pin a compatible runtime/toolchain and declare their supported subset. These examples do not imply that bundled adapters currently exist.

## 6. Build and verification

The root CMake build exposes the standalone \`reaper_polyglot\` static library and links it into the \`reaper_core\` aggregate. Native regression coverage is registered as \`native-polyglot-runtime-bridge-v1\` when \`REAPER_BUILD_TESTS\` is enabled.

The test covers registry construction/sealing, duplicate and malformed IDs, inspect-only gating, adapter capacity, exact lookup, host authorization, denied operations, budgets, malformed JSON/UTF-8/depth, adapter failure and malformed/oversized responses.

A passing bridge test proves the C17 routing/validation contract only. It does not prove the existence or semantic compatibility of any third-party compiler, runtime, frontend, VHS-IR lowering or sandbox.
