# VHS Foundry implementation status v1

**Application:** VHS Foundry  
**System:** VHS Language Fabric  
**Specification owner:** Reaper  
**Native host owner:** Pytyliki  
**Status:** first implementation vertical slice; not a production universal polyglot IDE.

## Delivered in the VLF feature branch

### Pytyliki Language Host

- C11 ABI v1 for fixed-capacity language, toolchain and adapter registries.
- Versioned structures, ID validation, hard entry-count limits and stable status codes.
- Read-only toolchain discovery by candidate names and PATH.
- Portable SHA-256 fingerprinting of the actual executable file; registration and execution admission re-check the expected digest.
- Adapter admission requires a caller-supplied signature-verification callback, declared capabilities/effects, network-denied policy, resource ceilings and positive/negative/boundary conformance evidence.
- Verified adapters can be resolved only after trust and conformance checks pass.
- Execution admission requires explicit consent, declared/granted capabilities and bounded memory/step/wall-time values.
- POSIX launch path requires Bubblewrap and uses unshared namespaces, a workspace-only writable bind, read-only system runtime roots, resource limits and timeout handling. It fails closed when Bubblewrap is unavailable.
- Windows launch path uses AppContainer, no network capabilities, a restricted environment, a Job Object and a temporary workspace ACL that is restored after termination. It fails closed when the AppContainer/Job setup fails.

### Explicit host limitations

- The registry remains process-memory state. Atomic persistent `.vlfp` adapter-manifest/signature installation is implemented, but loading/recovery of the registry after restart remains open.
- The trust callback is injected by the trusted host; this C11 slice does not ship a built-in Ed25519 keyring or signature implementation.
- Version probing is not run during discovery. A found path and SHA-256 fingerprint do not certify the toolchain's version or safety.
- The initial process backend returns status, exit code, elapsed time and diagnostics. Captured stdout/stderr, durable evidence records, cancellation handles and OS-enforced instruction-level step metering remain pending.
- The process sandbox and its platform policies have not yet received independent escape testing. Do not describe it as production-qualified.

## Reaper frontend and IR

- Native C17 lexer tokens now preserve source UTF-8 byte spans.
- Native expression AST nodes preserve byte ranges through literals, unary/binary operators and parenthesized expressions.
- AST JSON exposes byte-length and byte-span fields.
- Native C17 integer lowering and FFI carry the AST byte spans into native IR.
- Native IR verification bounds spans against the source length.
- Optimizer passes preserve source spans.
- VHS-IR v1 has a typed schema, Reaper-authored verifier/lowering fixtures, and a native C11 verifier in Pytyliki. The native verifier is a bounded caller-owned subset with scalar types, checked i64 operations and forward-only CFG; it rejects loops, cross-block SSA and unsupported operations.
- A new native C17 typed-expression pass now materializes i64/f64/text/bool/null types, checked i64 arithmetic, explicit panic effects and source spans; it rejects implicit conversions and unresolved identifiers without an explicit symbol environment. The FFI path requires this check before native lowering.
- The existing native Reaper C17 compiler remains an expression-level slice. The full program frontend, symbol/type environment, complete typed AST, complete grammar lowering, cross-module semantics and parity between all compiler/runtime tracks are not complete.

## Toolchain catalogue and GUI

- Reaper's toolchain catalogue lists 30 real compiler/interpreter/runtime profiles with candidate executable names and version-probe argument metadata.
- Pytyliki's native Win32 `vhs-foundry` target is an initial read-only shell: language list, language details, toolchain discovery and executable SHA-256 display.
- The shell now supports read-only file intake/preview (1 MiB cap, extension classification and UTF-8/binary distinction) and toolchain fingerprints. It still does not import full workspace trees, launch jobs, edit projects or display durable execution evidence.
- No toolchain is automatically downloaded or installed.

## Verification status

The new native C code and fixtures are wired into Pytyliki CMake/CTest and Reaper CMake test targets. CI has identified and driven fixes for several Windows secure-CRT and GUI portability issues. The latest full C11/Desktop Build and native CTest results are still pending; no green complete validation is claimed. GitHub CI and security workflows must complete before merge; no branch-protection bypass or direct merge is authorized.

## Next production gates

1. Run and fix the Pytyliki host C11 build and platform-specific AppContainer/Bubblewrap tests.
2. Add adapter-store loader/recovery and a built-in trusted Ed25519 keyring with signer/key rotation policy.
3. Add a complete Reaper program typed AST/symbol environment and a real VHS-IR producer/verifier call in CI.
4. Add adapter-specific compiler argument models and toolchain-version probes under the sandbox.
5. Add stdout/stderr capture, cancellation, durable evidence and measured resource enforcement.
6. Expand GUI to a workspace, import/adapter management and execution-evidence workflow.
7. Run differential suites and independent sandbox escape/permission tests for every supported adapter.
