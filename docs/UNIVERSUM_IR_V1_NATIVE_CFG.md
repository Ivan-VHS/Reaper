# Universum IR v1 — Native C17 CFG verifier

**Status:** experimental bounded verifier for the normalized in-memory scalar/CFG projection.  
**Canonical IR:** `universum.ir.v1`.  
**Implementation:** `src/universum_ir_v1.c`; public API: `include/reaper/universum_ir_v1.h`.

## Scope

The verifier accepts typed C records produced after a trusted caller has parsed and admitted a canonical module. It is not a JSON parser or serializer, does not perform source semantic analysis, execute instructions, or emit native objects. It is not yet fed directly by the Reaper source frontend. The Python Universum adapter remains the executable reference.

The initial native profile admits signed and unsigned fixed-width integers (1–64 bits), boolean and unit; `const.int`, `const.bool`, `value.copy`, and `arith.add.checked`; and `return`, `branch`, `conditional_branch`, and `unreachable`. Only the `panic` effect is currently supported. Unknown opcodes and unsupported effects fail closed.

## Verified invariants

- Unique bounded type, source, function, block, instruction, SSA value and entry-point identifiers.
- UTF-8 byte-based half-open source spans bounded by their declared source.
- CFG entry, successor validity, full reachability and dominance using the existing CFG analysis.
- SSA definition-before-use, cross-block dominance and unique identifiers.
- Block-parameter arity, argument availability and exact type agreement on every edge.
- Scalar operation signatures, integer width/range, checked-add panic effect, return type and boolean branch condition.
- Module/function/effect declarations and deterministic failure on unsupported profile features.

The API uses caller-owned workspaces and performs no heap allocation. The workspace's internal dominance graph pointer is invalidated before the verifier returns, on both success and failure.

## Resource limits

| Resource | Bound |
|---|---:|
| Types / module | 128 |
| Functions / module | 256 |
| Sources / module | 64 |
| Blocks / function | 256 |
| Block parameters | 64 |
| Operands / instruction | 2 |
| Instructions and SSA definitions / function | 4,096 |
| CFG successors / terminator | 2 |

The caller interns canonical string identities into non-colliding 32-bit IDs and keeps the reverse mapping for diagnostics. ID zero is reserved for absent SSA values. The caller supplies UTF-8 byte offsets; the verifier has no source bytes and therefore cannot independently validate UTF-8 decoding.

## Build and tests

The verifier source is compiled into the existing `reaper_cfg_dominance` CMake library; the existing native CFG CTest executable now includes scalar Universum checks. The compiler workflow also compiles and runs this integrated fixture under strict C17 warnings-as-errors.

The focused local verifier suite passed 15 groups with `-std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`, AddressSanitizer and UndefinedBehaviorSanitizer. The full repository CMake/Python suite and GitHub Actions result remain separate acceptance gates.

## Remaining production gates

1. A Reaper-authored source frontend and semantic producer for canonical Universum IR.
2. Native envelope/schema/profile admission, deterministic serialization and source-ID mapping.
3. Differential testing against the Python reference over a shared positive/negative corpus.
4. Full ownership, regions, cleanup, memory/effect tokens and non-scalar operations.
5. Native execution/backend lowering, ABI, object/relocation, loader and runtime qualification.
6. Clean-machine bootstrap, fuzzing, full repository CI and release evidence.

Until these gates pass, the implementation is a native verifier component for the explicitly listed normalized scalar/CFG profile—not a complete production compiler or AOT toolchain.
