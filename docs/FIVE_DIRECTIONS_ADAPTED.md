# Five Development Directions — Reaper Adaptation

**Reviewed:** 2026-12-01  
**Product owner:** Reaper language, compiler, runtime and developer workbench  
**Status:** implementation roadmap grounded in the current source tree; roadmap items are not delivery claims

## 1. Product boundary

The five source directions do not map one-to-one onto five standalone products. Reaper is the canonical source language and the place where system behavior, policies, build intent and orchestration are expressed. Its native C17 track and versioned host/device interfaces provide the implementation boundary while the compiler and runtime mature.

Reaper is **not** a driver installer, a bootable operating system, a physical device programmer or an audio synthesizer. It can describe and validate contracts for those systems, compile bounded target code, and orchestrate approved native services. It must not claim the privileged effect itself.

### Evidence vocabulary

| Status | Meaning |
|---|---|
| **Implemented** | The exact behavior exists in source and has a passing test or operational check |
| **Partial** | A bounded subset exists; the remaining limits are named |
| **Planned** | No implementation evidence yet; acceptance work is listed |
| **Not a Reaper responsibility** | Another product or trusted host owns the operation |

A schema, token reservation, registry entry, design, generated scaffold or API catalogue is not proof that a runtime operation exists.

## 2. Direction A — Driver engineering and device contracts

**Reaper role:** language and compiler-side description, static validation and safe host-adapter calls.  
**Not Reaper's role:** installing, updating, signing, loading or rolling back host drivers.

### Current baseline

- `.rpr` source, parser, reference runtime and a partial native C17 compiler.
- QCS is a separate hardware-domain syntax/validation frontend.
- The native MMIO API validates region/register descriptors, widths, bounds, alignment, access policy, byte order, ordering metadata and capability grants before calling a supplied host bus.
- Embedded project tooling provides reference MCU profiles, Flash/SRAM budgets, linker-script generation and explicit cross-compiler invocation.
- No physical MMIO mapping, real interrupt registration, DMA allocation, board flashing, driver loading or privileged OS operation is delivered by these components.

Evidence: `docs/HARDWARE_LANGUAGE.md`, `docs/EMBEDDED_C_WORKBENCH.md`, `include/reaper/hardware.h`, `src/hardware.c`, `reaper/embedded.py`, `reaper/qcs.py`.

### Work plan

**[P0] Make the device contract reviewable before execution.**
- Freeze a versioned target manifest: architecture, ABI, endianness, address width, memory regions, register widths/access modes, IRQ/DMA declarations and required effects.
- Make QCS validation reject unknown domains, duplicate names, overlapping or out-of-range regions, invalid register widths and impossible access modes.
- Keep all device access behind a host-supplied adapter. The default test adapter is deterministic and in-memory.
- Preserve source locations and stable diagnostics for invalid target declarations.
- Treat target descriptions and vendor SVD/XML/TOML inputs as untrusted bounded data.

**[P1] Connect contracts to native lowering.**
- Lower only the explicitly supported typed hardware operations into the canonical IR.
- Require a target profile and an explicit `mmio.read`, `mmio.write`, `irq` or `dma` effect/capability declaration.
- Reject native compilation when the selected backend cannot honour the declared effect.
- Generate inspectable register/ABI metadata and a host adapter stub; do not silently map device memory.

**[P2] Qualify physical integrations.**
- Add simulator-backed tests first, then hardware-in-the-loop qualification for a named board and toolchain.
- Require a documented operator procedure, recovery path, device identity check and a separate approval for irreversible device operations.
- Keep package signature verification, OS driver installation and driver rollback in a dedicated privileged product/service, not the Reaper runtime.

### Acceptance

1. Invalid region overlap, alignment, width, access mode and capability requests fail before the host callback.
2. Negative tests prove that no callback runs after a rejected capability or target mismatch.
3. A fake bus can replay read/write sequences deterministically and is the default CI path.
4. Physical access is not claimed until an independently qualified adapter and hardware test exist.
5. No `.rpr` program can install a host driver or gain privilege merely by importing a module.

## 3. Direction B — Processor and target programming

**Reaper role:** express typed low-level code and compile it for a declared processor/ABI.  
**Native execution role:** Pytyliki supplies approved native primitives through a versioned ABI; Reaper owns language semantics.

### Current baseline

- The native compiler accepts a bounded scalar subset: integer bindings/functions, branches, loops, checked i64 arithmetic, booleans and simple strings.
- The current AOT route emits C17 and invokes an installed GCC/Clang-compatible host compiler.
- Native C17 frontend work includes a lexer, expression parser, owned AST, checked integer IR, constant folding and limited lowering.
- Reaper includes target-aware typed registry contracts, a processor/kernel policy model and MCU reference profiles.
- There is no complete ISA backend, general object/ELF writer, linker/loader, cross-target ABI qualification, SIMD dispatch or full language/native parity.

Evidence: `docs/NATIVE_COMPILER.md`, `docs/HARDWARE_LANGUAGE.md`, `docs/PROCESSOR_KERNEL_MODEL_V1.md`, `reaper/native_compiler.py`, `src/`, `include/reaper/`.

### Work plan

**[P0] Stabilize the machine contract.**
- Specify fixed-width integers, pointer width, alignment, endianness, calling convention and data layout for each supported target.
- Freeze canonical typed IR invariants, source-map/Span representation, error behavior and overflow semantics.
- Reject unsupported target/ABI combinations before code generation.
- Keep the scalar C17 backend deterministic and preserve checked arithmetic.

**[P1] Grow systems semantics in dependency order.**
- Add typed arrays/slices, explicit pointer/reference forms, regions, ownership and deterministic drop/defer semantics only after the type/IR model is specified.
- Add `no_alloc`, IRQ-safe and DMA-buffer contracts as effects and verifier rules, not as comments or naming conventions.
- Add ABI conformance fixtures for Reaper↔Pytyliki calls and MCU calling conventions.
- Add target-specific scalar lowering before any architecture-specific intrinsics.

**[P2] Add optimized backends.**
- Runtime CPU feature selection and SIMD lowering only after scalar reference behavior is complete.
- ELF/object emission, relocation, linker and loader stages as separate verified milestones.
- Keep processor-specific optimizations optional and compare them against the scalar reference implementation.

### Acceptance

1. Every emitted operation is defined by the target ABI and canonical IR.
2. Checked overflow, division edge cases, alignment and calling convention have golden vectors.
3. Reference runtime, VM and native output match for every construct declared in the native subset.
4. A target is not marked supported based on compiler availability alone; it needs ABI, simulator and target-build evidence.
5. SIMD results match scalar results within a declared numeric tolerance and never run when the OS has not enabled the required vector state.

## 4. Direction C — Reaper language and toolchain

**Priority:** this is Reaper's primary product direction.

### Current baseline

- The reference runtime provides lexer/parser, tree-walk execution, modules, REPL and CLI.
- A bytecode VM exists as a second execution engine.
- Static analysis is conservative and partial; unknown host/module values remain unknown.
- LSP/DAP and Windows Studio provide documented protocol/UI subsets.
- Native C17 is partial. Reserved syntax and proposed system constructs do not imply executable semantics.

Evidence: `LANGUAGE.md`, `docs/FEATURES.md`, `docs/IMPLEMENTATION_ROADMAP.md`, `reaper/lexer.py`, `reaper/parser.py`, `reaper/runtime.py`, `reaper/vm.py`.

### Work plan

**[P0] Preserve one normative language contract.**
- Maintain the grammar, precedence, evaluation order, scope, mutability, module resolution, numeric behavior and resource limits in versioned documentation.
- Preserve UTF-8 source handling and stable source positions across lexer, parser, diagnostics, formatter, LSP and VM.
- Give every public diagnostic a stable code, source range and actionable help; lock important messages with golden tests.
- Keep tree-walk and VM semantics aligned and ensure quotas apply to both.

**[P1] Complete the everyday developer loop.**
- Extend type checking only when inference is conservative and sound for the supported construct.
- Keep modules, filesystem resources, native FFI and host effects explicit and bounded.
- Make formatter output idempotent; test REPL multiline input, LSP UTF-16 positions, DAP state and cancellation.
- Maintain executable examples as conformance fixtures; each example must run or be explicitly marked as a non-executable contract illustration.

**[P2] Expand the ecosystem after semantics are stable.**
- Package manager/lockfile, documentation generator, richer debugger and additional standard-library domains.
- Self-hosting bootstrap and native compiler expansion only behind tree/VM/native parity.
- Do not add syntax merely to imitate another language.

### Acceptance

1. Grammar and semantic fixtures pass on every supported runtime/VM path.
2. Diagnostics have stable codes and source spans; malformed and deeply nested input fails safely.
3. Formatter is idempotent and examples are executed in CI.
4. Native parity is claimed only for the exact tested subset.
5. No bootstrap runtime/tool is retired before a replacement passes the relevant golden, differential, CLI, LSP/DAP and regression suite.

## 5. Direction D — Operating-system and platform integration

**Reaper role:** capability-gated system ABI, application/runtime contract and future Duck OS target.  
**Not Reaper's role:** owning the kernel, scheduler, filesystem driver or privileged syscall implementation.

### Current baseline

- System Runtime ABI v1 declares versioned process, thread, synchronization, filesystem, clock, network, crypto and desktop operations.
- Native C17 host dispatch validates ABI version/size, operation, capability, pointer/length consistency and bounded I/O before invoking a supplied host callback.
- DABI64 Desktop Host provides separately validated request/response framing.
- These are host contracts, not proof that an operating-system syscall backend, IPC service, compositor, scheduler or kernel exists.
- The processor/kernel model is a deterministic policy model, not a context-switching scheduler.

Evidence: `docs/SYSTEM_RUNTIME_ABI_V1.md`, `docs/DABI64_DESKTOP_HOST_V1.md`, `docs/PROCESSOR_KERNEL_MODEL_V1.md`, `include/reaper/system.h`, `src/system.c`, `src/dabi64_desktop.c`.

### Work plan

**[P0] Protect the ABI boundary.**
- Keep operation IDs additive and versioned; freeze structure sizes, offsets, endianness and maximum payloads.
- Test missing capabilities, unknown operations, invalid pointers, size overflow, over-reported output and host callback failure.
- Default to zero capabilities and no implicit privilege escalation.
- Define per-operation ownership, cancellation, idempotency and error mapping before implementing a platform adapter.

**[P1] Add one trusted adapter at a time.**
- Implement a local simulator/fake host with contract tests.
- Define Duck OS adapter requirements for process, memory, filesystem, clock, IPC, window and device services.
- Keep Windows/Linux developer-host adapters separate from the Duck OS target ABI.
- Require caller identity and capability grants to come from the trusted host/kernel, never from caller-supplied metadata.

**[P2] Qualify privileged services.**
- Kernel/driver IPC, process isolation, real scheduling, device access and update staging require a separately scoped OS repository and kernel-side tests.
- Add QEMU/HIL tests only when a bootable target and adapter exist.

### Acceptance

1. A denied operation never reaches the host callback.
2. ABI v1 layout and wire framing are covered by static assertions and golden byte vectors.
3. The fake host can test the complete call lifecycle without an OS.
4. Duck OS integration is marked planned until the kernel side validates sender identity and capabilities.
5. Reaper never falls back to raw syscalls or arbitrary physical addresses.

## 6. Direction E — Sample generation and DSP orchestration

**Reaper role:** deterministic recipe validation, workflow orchestration and typed DSP-graph metadata.  
**DSP engine ownership:** VentuSample. Pytyliki may provide selected low-level kernels through an approved ABI. Reaper is not the synthesizer or mastering engine.

### Current baseline

- Jora validates requests and produces application scaffolds; this is not sample synthesis.
- Reaper can call explicitly selected native libraries through the opt-in FFI path.
- The repository has audio-related request/translation metadata but no implemented oscillator bank, drum synthesizer, sample renderer, mastering chain, WAV writer or VST3/CLAP plugin runtime.

Evidence: `docs/JORA_APPLICATION_FACTORY.md`, `docs/IMPLEMENTATION_ROADMAP.md`, `reaper/ffi.py`, `reaper/native.py`, federation manifests.

### Work plan

**[P0] Define the orchestration contract only.**
- Use a versioned recipe manifest for source, seed, algorithm version, sample rate, channel layout, format, parameter bounds and expected output metadata.
- Validate the recipe and resource budget before invoking a native renderer.
- Record provenance, hashes and analysis reports; keep source samples immutable.
- A missing renderer must fail explicitly rather than produce placeholder audio.

**[P1] Integrate the owning DSP engine.**
- Define a typed graph envelope for source → generator → processors → analysis → export, including buffer ownership, latency, channel layout and deterministic seed behavior.
- Invoke VentuSample or an approved Pytyliki kernel via an explicit versioned ABI.
- Separate one-shot measurements (sample peak, RMS/attack-window measures, true peak when actually implemented) from long-program loudness. Do not use integrated LUFS as the sole target for very short hits.
- Preserve bypass, dry/wet, parameter provenance and reproducibility in the recipe.

**[P2] Add editor and plugin workflows.**
- Preview, A/B and sample-pack export stay with the audio product; Reaper supplies orchestration, policy and build automation.
- No plugin or renderer capability is claimed until it is delivered in the owning repository.

### Acceptance

1. Identical renderer version, recipe and seed produce the declared deterministic result.
2. Reaper validates metadata and bounds without loading an untrusted native library implicitly.
3. The graph ABI defines sample format, ownership, rate, channel count, maximum frames, latency and error behavior.
4. One-shot and long-form loudness policies are separate.
5. Audio rendering/mastering is attributed to VentuSample or another explicitly selected engine, not to a Reaper metadata layer.

## 7. Cross-repository contract: Reaper ↔ Pytyliki

| Responsibility | Owner | Rule |
|---|---|---|
| Source language, grammar, type/effect semantics, diagnostics | Reaper | One canonical language; Pytyliki does not fork syntax |
| Application/domain policy and orchestration | Reaper | Keep policy in `.rpr` and versioned contracts |
| Native compute, processor/memory primitives and DSP kernels | Pytyliki | Expose stable C ABI; caller owns buffers unless contract says otherwise |
| Privileged OS and physical device operations | Trusted OS/driver adapter | Neither language nor generic C ABI grants privilege |
| Sample synthesis and mastering product | VentuSample | Reaper may orchestrate; Pytyliki may supply bounded kernels |

The existing Pytyliki integration demonstrates explicit-path ABI v1 calls for vector norm, dot, distance and orthogonality. It does not demonstrate operating-system services, audio rendering, driver installation or arbitrary plugin loading.

## 8. Delivery order

1. **Language correctness:** grammar, spans, diagnostics, runtime/VM parity and runnable examples.
2. **ABI correctness:** fake host tests, capability denial, stable DABI64 and host-call contracts.
3. **Hardware/processor contracts:** typed target manifests, MMIO validation, target ABI and scalar backend parity.
4. **Target qualification:** simulator first, then one named toolchain/board or OS adapter at a time.
5. **DSP orchestration:** versioned recipe/graph contracts, then integration with the owning audio engine.

A direction moves from Planned/Partial to Implemented only when its acceptance tests and CI evidence exist. Do not count registry size, reserved tokens, generated scaffolds or documentation volume as implementation progress.
