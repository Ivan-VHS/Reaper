# Reaper runtime execution model

**Scope:** current hosted reference/VM execution and the partial native C17 AOT track.  
**Authority:** the Semantic Core and versioned conformance corpus define language behavior; runtime implementations must conform to them.

## 1. Runtime tracks and ownership

| Track | Owns | Current maturity |
|---|---|---|
| Reaper compatibility execution host | Tree-walk execution, host built-ins, module loading, memory/resource accounting, debugging and system-function adapters | Transitional compatibility implementation; not the target production runtime |
| Reaper bytecode VM | Verified Canonical IR assembly and stack execution | Implemented for the current verified IR subset; shared host services remain transitional |
| Native C17 backend | Bounded generated program support and embedded string/array/map helpers | Partial backend; not yet feature-equivalent to the complete Reaper language surface |

These are execution backends, not three independent language definitions. A feature is not considered cross-backend merely because it has a descriptor, catalogue row, ABI header or generated-code helper. It needs source-level lowering, runtime behavior and conformance evidence on every backend that claims support.



**Production-direction note:** Reaper is the language, semantic authority and target runtime. The current broad compatibility host still contains a legacy Python implementation dependency; that dependency is migration debt, not an accepted product runtime or tooling architecture. It may remain only until the native Reaper bootstrap, CLI, runtime services and conformance suite pass on a clean host with Python absent.



**Current migration snapshot (2027-01-01):** the repository tracks no `.py` source files, but the Python package metadata and several CI compatibility-host invocations remain. The package/CI references are not target architecture and block a Python-free production claim until they are replaced by Reaper-native tooling. The bounded native C17 backend is independently buildable but does not yet provide full language/toolchain parity.

## 2. Interpreter bootstrap

The `Interpreter` is the composition root for one hosted execution context. Bootstrap order is intentional:

1. Validate execution and capsule limits; create the global lexical environment and per-session counters.
2. Create the managed-memory tracker, deterministic file-resource manager, module loader and MAZA coordinator.
3. Attach debugger and consent policy, then create the cooperative worker-budget stack and the `ReaperSystemFunctions` facade.
4. Configure optional capsule storage and host FFI policy.
5. Install language built-ins and system-function adapters into the global environment.

`OverrideAuthority` is injected by the embedding host. Reaper source does not receive an API that can mint override tokens. Native FFI is disabled unless the host explicitly opts in.

## 3. Top-level run lifecycle

A call to `Interpreter.run(source, filename, engine, syntax)` is one execution session:

1. Validate the selected engine and reset the instruction counter for this top-level program.
2. Parse the source using the selected syntax profile.
3. Enter the module-loader root and execute through tree-walk or verified bytecode.
4. On every exit path, close managed files, close loaded FFI libraries, end the module root, clear transient execution references and collect unreachable tracked objects.

The global environment and module cache intentionally survive successive top-level calls on the same interpreter. This supports the persistent REPL without allowing one REPL statement to consume the next statement's instruction quota. Call depth is still bounded across nested Reaper functions.

## 4. Resource and execution limits

| Limit | Default / rule | Meaning |
|---|---|---|
| Instruction budget | 1,000,000 steps per top-level run | Cooperative interpreter/VM instruction ceiling |
| Call depth | 256 nested Reaper calls | Prevents unbounded language-level recursion |
| Collection size | 100,000 items | Bounds materialized language collections |
| Text size | 1,000,000 characters | Bounds constructed text values |
| Managed heap | 64 MiB estimate | Tracks reachable host objects; not a process RSS cap |
| Open files | 64 handles | Deterministic resource quota |
| Worker deadline | Caller-supplied milliseconds | Checked at Reaper execution checkpoints |
| Worker memory | Caller-supplied tracked-region bytes | Accounts tracked allocations, not arbitrary host allocations |

Worker deadlines use a monotonic clock. A worker budget can stop cooperative Reaper code at execution checkpoints, but it cannot pre-empt a blocking host call or enforce an OS-level CPU, memory, thread or process limit. The compatibility host is not a security sandbox.

## 5. Host and privilege boundary

- File access is mediated by the resource manager and explicit file built-ins; resources are closed at the end of each run.
- Native FFI requires explicit host opt-in and remains a trust boundary.
- System functions are available through the reference runtime and its bytecode VM path. They do not imply native C17 parity.
- Network, shell, process, device, DMA, firmware and hypervisor operations require separately authorized host/platform adapters; a catalogue declaration is not an implementation or capability grant.
- Heap statistics are accounting estimates. They must not be described as hard process-memory isolation.

## 6. Native resource-runtime maturity

`include/reaper/resource_runtime.h` currently freezes the Resource Runtime ABI records, tags, flags and layout checks. It does **not** provide a complete handle registry or executable file/SQLite runtime. The resource-aware HIR/MIR and ownership design in `RESOURCE_HANDLE_IO_SQLITE_IR_RUNTIME_V1.md` remains a separately gated implementation track. Generated code must fail closed when it requests a resource operation that the selected native backend does not support.

## 7. Verification gates

A runtime change must keep these gates aligned:

- bootstrap/API tests: Interpreter construction, public exports, injected host authorities and installed built-ins;
- session tests: per-run instruction budgets, persistent globals, cleanup after success and failure;
- semantic tests: identical observable values, value types, diagnostics and output for the tree-walk and VM fixtures;
- resource tests: ownership checks, deterministic cleanup, quota failures and FFI opt-in;
- native tests: C17 build, ABI layout checks and positive/negative fixtures for the explicitly supported subset.

A passing C header/ABI test does not prove resource-lifetime safety or native execution parity. A passing reference-runtime test does not prove a feature exists in the native backend.
