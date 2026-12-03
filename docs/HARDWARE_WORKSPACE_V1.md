# Reaper Hardware Workspace v1

**Implementation:** selfhost/hardware_workspace.rpr  
**Conformance:** tests/hardware_workspace_conformance.rpr + tests/test_hardware_workspace.py  
**Schema namespace:** reaper.hardware.*.v1

Hardware Workspace v1 moves the planned target, board, memory, compiler-inspection, budget, simulator/debug and authorization contracts into executable Reaper source. The module is intentionally policy-first: a Reaper program can validate a complete project description and inspect adapter-supplied snapshots without acquiring host or physical-device privileges.

## Implemented Reaper contracts

| Surface | Contract and behavior | Boundary |
|---|---|---|
| Target profiles | Versioned target tuple: triple, architecture, CPU feature set, ABI, pointer width, endian, toolchain fingerprint, linker script and memory regions. Architecture/triple/word-width combinations are checked. | Metadata validation; compiler probing and target-qualified code generation remain separate. |
| Hardware manifest | Typed peripheral and register records: MMIO base/span, address space, endian, capability name, offset, width, reset value and access policy. Bounds, alignment, reset ranges and overlapping descriptors are rejected. | Descriptors do not map physical addresses or invoke bus callbacks. |
| Memory map | Flash, SRAM, ROM, MMIO, reserved and DMA regions; power-of-two alignment, overflow-safe bounds, unique names and non-overlap checks. Section placement checks region compatibility and overlap. | Does not replace the vendor reference manual or a board-qualified linker script. |
| Compiler inspector | Versioned inspection-IR projection with explicit value type, effect, ownership and source span per instruction; validates opcodes and branch targets and derives basic-block leaders. Assembly/object descriptors are checked against the selected target and artifact metadata. | Inspection projection is an interchange contract, not automatic native HIR/MIR/CFG generation. Artifact validation does not compile or disassemble files. |
| Resource budgets | Independent ceilings and measured usage for stack, heap, static sections, interrupt stack and DMA. | Values are supplied by a build/analyzer adapter; the Reaper contract does not estimate stack depth or heap use by itself. |
| Simulator and debugger | Shell-free argv launch plan for fake-bus/QEMU profiles; validation of adapter snapshots; captured register lookup, captured-memory reads and breakpoint metadata. | Launch is not performed. Debug reads operate only on caller-supplied snapshots; there is no live QEMU process, GDB server or vendor probe connection in this module. |
| Hardware authorization | Per-project capability/action allowlists, declared adapter identity and explicit unprivileged/brokered boundary. Rejected requests produce no grant; accepted requests return a preflight-only audit event. | This is not the trusted OS/driver authorization authority, identity attestation, persistent audit storage or a physical operation dispatcher. |

## Reaper data shapes

The source intentionally uses fixed-position lists so that the contracts are executable by the current Reaper language runtime without inventing unimplemented struct or aggregate syntax.

**Target profile**

[schema, id, triple, architecture, cpu_features, abi, pointer_bits, endian, toolchain_fingerprint, linker_script, memory_regions]

The toolchain fingerprint is [compiler, compiler_version, linker, linker_version, sysroot, target_triple, flags]. Each memory region is [name, kind, start, byte_count, alignment, endian].

**Hardware manifest**

[schema, target_id, peripherals]  
A peripheral is [name, base, span, address_space, endian, required_capability, registers]. A register is [name, offset, width_bits, endian, reset_value, access_policy].

**Section placement and budgets**

A section is [name, section_kind, region_name, start, byte_count, alignment]. Budgets and usage use the same ordered five-element vectors: [stack, heap, static_sections, interrupt_stack, dma].

**Compiler inspection interchange**

[reaper.hardware.inspection-ir.v1, source_name, instructions]  
Each instruction is [opcode, value_type, effect, ownership, argument, source_span]; a source span is [file, line, column, end_line, end_column]. This intentionally enriches the existing canonical opcode stream with explicit annotations while keeping that stream's own schema and semantics unchanged.

**Debug snapshot**

[schema, target_id, engine, adapter_id, state, registers, memory_regions, breakpoints]  
A register row is [name, width_bits, captured_value]; a memory row is [base_address, captured_byte_list]. Reads outside those captured byte lists fail closed.

**Authorization policy**

[schema, project_id, adapter_id, privilege, capabilities, actions, audit_required]  
A returned audit event is [schema, project_id, adapter_id, action, capability, preflight_only]. The host adapter is responsible for persistent storage and the actual authorization decision at the privilege boundary.

## Verification

Run the Reaper-language contract suite through the normal Python compatibility runtime:

python -m unittest tests.test_hardware_workspace -v

The fixtures cover valid STM32F0-style target/project data and negative cases for address overlap, target-width mismatch, budget overrun, section overlap, misaligned registers, invalid branch targets, adapter mismatch, undeclared actions and reads outside a captured memory snapshot.

## Explicit non-claims

The Reaper-source policy module itself does not perform physical MMIO mapping, board flashing, firmware deployment, interrupt registration, DMA transfer, privileged driver loading, vendor-probe discovery, or live target debugging. A separate Linux native C transport is now available for UIO-exported MMIO maps; see [Linux UIO physical MMIO backend](LINUX_UIO_HARDWARE_BACKEND.md). That transport still requires a reviewed kernel UIO driver, exact map identity, OS device-node permissions and board-specific hardware-in-the-loop qualification. The repository does not claim that every target in the advisory MCU catalogue has an installed cross-compiler or a physical transport.
