# Reaper-native CLI and hosted application runtime v1

**Contract:** `reaper.native-cli-runtime/v1`  
**Status:** migration architecture and acceptance gates; not an implementation-completion claim  
**Semantic authority:** Reaper Semantic Core and its versioned conformance corpus  
**Primary native ABI:** DABI64 / System Runtime ABI v1  
**First adopter:** OPlague native CLI and its separately versioned web profile

## 1. Goal

A Reaper-authored program must be capable of running as a native command-line application without starting Python, invoking Bash/PowerShell, or delegating language execution to another application-language runtime.

The host shell is only an interactive command-entry surface. The launched executable receives the operating system's structured argument vector and performs its work internally through Reaper's compiler/runtime and explicitly granted native host services.

The target user experience for the first adopter is:

```text
oplague web-check examples/web/hello.opl
oplague serve examples/web/hello.opl
```

This is a Reaper runtime acceptance target. It is not a claim that those commands or the OPlague web profile are currently implemented.

## 2. One language authority, multiple native mechanisms

Reaper owns:

- source grammar, module identity and import semantics;
- name and type resolution;
- canonical typed IR, effects and capability requirements;
- route/configuration policy and deterministic execution order;
- diagnostics, errors, source maps and resource budgets.

The native host owns only platform mechanisms:

- process argument delivery and process lifetime;
- filesystem handles and bounded file I/O;
- sockets and network I/O;
- clocks, timers, synchronization and allocation;
- OS-specific error normalization.

The host must not become a second language implementation. It may not parse Reaper or OPlague source, infer program semantics, choose routes or reinterpret a failed Reaper operation.

## 3. Current foundation and exact gap

The repository already has several usable pieces:

- a Reaper-authored lexer/parser and a bounded compiler pipeline in `selfhost/`;
- versioned Typed AST, HIR/MIR/IR contracts and structural verification;
- a C17 DABI64 runtime with owned values, strings, collections, iterators and runtime-call dispatch;
- a DABI64 program interpreter with constant strings, calls, branches and explicit execution-frame cleanup;
- a native System Runtime operation catalogue with process, filesystem, clock, network and cryptographic domains;
- native C17 command-line tools built by CMake.

These pieces are not yet one production execution path. The documented compiler release candidate remains a bounded scalar slice: functions/calls, imports/exports, collections, ownership across the full grammar and native text emission are not complete. The DABI64 runtime-call interpreter is broader than the current compiler lowerer; its canonical IR lowerer still rejects operations outside the integer subset. The System Runtime ABI catalogue and its validators do not imply that source-level bindings, a real platform socket/filesystem provider or a complete native application runtime exist.

The release must preserve these boundaries. A C executable that only tokenizes or evaluates one integer expression is not a native Reaper application runtime.

## 4. Required native CLI contract

### Process entry

Introduce a versioned process entry contract with:

- bounded `argc`, argument byte lengths and total argument bytes;
- UTF-8 validation and deterministic handling of invalid arguments;
- explicit working-directory identity rather than an implicit ambient path;
- a minimal, allowlisted environment view;
- a stable process exit code and structured diagnostic output;
- cancellation/termination delivery and deterministic cleanup.

Arguments are values. They are never concatenated into a command string and passed to a shell.

### Module and package loading

The production runner must resolve only declared, versioned Reaper modules:

- deterministic source/module identity and dependency order;
- workspace/package-root confinement;
- traversal and symlink-escape rejection;
- duplicate/cycle/depth limits;
- stable lock/provenance data for reproducible builds;
- fail-closed behavior for an unavailable or incompatible module.

Dynamic host-language imports and implicit Python/Rust/Node package evaluation are excluded.

### Native compiler and runtime

The end-to-end pipeline is:

```text
source + module graph
        -> Reaper lexer/parser
        -> resolver/type/effect checker
        -> canonical verified Typed IR
        -> HIR / CFG / verified MIR
        -> optimized verified MIR
        -> DABI64 or target-native lowering
        -> native object/executable
        -> process entry + owned runtime
```

Each transition needs a versioned contract, verifier and conformance gate. Unsupported syntax or effects fail with stable diagnostics before execution; a parser accepting a token is not evidence that the backend implements it.

## 5. DABI64 bindings required for hosted applications

The existing DABI64 value/runtime and program-execution layers should be reused, not duplicated. The missing integration is source-to-runtime lowering and platform service binding.

At minimum, the first hosted CLI profile needs:

| Domain | Required language/runtime behavior | Host responsibility |
|---|---|---|
| Process | Read typed `argv`, request exit, observe cancellation | Supply immutable arguments and process lifecycle |
| Filesystem | Open/read/stat/close through typed handles | Enforce root, rights, size and symlink policy |
| Network | Create/bind/listen/accept/receive/send/shutdown through typed handles | Enforce NETWORK grant, endpoint policy, deadlines and byte limits |
| Clock | Monotonic deadline and timeout operations | Supply monotonic clock/timer mechanism |
| Memory | Owned values, frames, deterministic drop | Supply bounded allocator and release hooks |
| Diagnostics | Structured code, source span and bounded message | Write to the caller's stderr/output handles |

Every host call must validate ABI version, structure size, opcode, capability, handle kind/ownership, pointer/length pairs, arithmetic overflow and declared limits before touching an OS resource. A denied capability must fail before the platform operation begins. No ambient authority, shell execution, environment-based library search or automatic privilege escalation is allowed.

The network catalogue's `net.socket_open`, `net.connect`, `net.send`, `net.receive`, `net.shutdown` and `net.resolve` identifiers are declarations, not source-level language support. Bind them only through a reviewed host adapter and tests.

## 6. Implementation sequence

### RCLI-1 — source and process contract

- Freeze `argv`, environment, working-directory, exit and diagnostic ABI records.
- Extend the Reaper frontend to represent argument values, text, functions/calls, modules and structured errors.
- Add typed/effect rules and negative conformance cases.
- Preserve canonical source spans and module provenance.

**Gate:** Reaper frontend golden tests and deterministic diagnostics pass without calling the Python reference runtime for the supported CLI slice.

### RCLI-2 — canonical IR to runtime

- Extend typed lowering and verification for text, arrays/records used by command configuration, function calls and multi-block control flow.
- Lower every supported operation into the canonical verified IR, never a parallel AST-to-host shortcut.
- Extend DABI64 lowering to the required runtime calls and explicit effect tokens.
- Generate ownership/drop cleanup on normal return, error, cancellation and every control-flow edge.

**Gate:** malformed IR, wrong arity/type, missing drop, invalid branch, denied-effect and step/memory-limit tests fail closed.

### RCLI-3 — native host services

- Implement versioned process, filesystem, clock and network adapters for each supported OS.
- Keep host handles opaque and process-owned.
- Apply endpoint/path/byte/deadline quotas at the host boundary.
- Ensure partial I/O, zero-progress, disconnect, timeout and cancellation are deterministic.

**Gate:** native adapter tests, hostile-input tests, sanitizer runs and cross-platform conformance pass.

### RCLI-4 — executable and bootstrap

- Produce a standalone native executable from the Reaper-authored source/compiler/runtime path.
- Rebuild the compiler in consecutive deterministic stages from a clean checkout.
- Run the same language conformance corpus on the seed and rebuilt compiler.
- Verify that the production executable starts and executes without Python or shell scripts.

**Gate:** Reaper 0 -> Reaper 1 -> Reaper 2 rebuild agreement plus full supported-feature conformance on each declared target.

### RCLI-5 — adopter migration

- Port one application command surface at a time.
- Keep old implementations only as explicit compatibility oracles while the native path is being qualified.
- Compare stdout/stderr, exit status, structured diagnostics, filesystem/network effects and cleanup.
- Switch release entry points only after the native path passes its own gates.

**Gate:** consumer integration tests pass from a clean checkout with no hidden application-runtime process.

## 7. OPlague hosted-web profile as the first vertical slice

OPlague's current OPL v1 is a declarative read-only inspection DSL. Web hosting must be a separately versioned declarative profile; it must not turn OPL v1 into a general scripting language.

The first profile should compile to a finite route table and response plan. Reaper validates methods, route identity, response metadata, path confinement and effects. The OPlague native host provides the listener and HTTP framing. `web-check` must be pure with respect to network operations; `serve` requires an explicit NETWORK capability and defaults to loopback.

The host may parse HTTP bytes, but it must not interpret the source profile. Reaper remains the only owner of route semantics and policy.

## 8. Verification and retirement rule

The runtime is not complete until:

- all supported compiler constructs pass source/frontend/IR/DABI64 differential conformance;
- source-to-runtime lowering is verified and retains provenance;
- all host operations have ABI, capability-denial, bounds, lifetime and error tests;
- no resource remains live on success, error, panic, cancellation or timeout;
- native CLI smoke tests run on clean supported hosts;
- bootstrap is reproducible and does not use Python or shell scripts in the production execution path.

Python may remain a temporary compatibility oracle. It must not remain a hidden production launcher, compiler stage, runtime provider or required test runner for the native slice. Remove each transitional component only after its replacement and parity evidence are recorded.

This contract identifies the work required to make a native Reaper CLI real. It does not claim that full Reaper self-hosting, all source-level system bindings or the OPlague web runtime are currently implemented.
