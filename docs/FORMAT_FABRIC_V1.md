# Reaper Format Fabric v1

**Owner:** Reaper language/toolchain  
**Native ABI:** reaper_format_fabric v1 (C17, caller-owned memory)  
**Policy:** selfhost/format_fabric_policy.rpr  
**Canonical interchange:** Universum IR v1 (`universum.ir.v1`)  
**Compatibility interchange:** VHS-IR v2 (`vhs.ir.v2`, frozen adapter format)  
**Status:** bounded native slices; general HTML5, full SQL dialects and universal source-to-native lowering remain out of scope.

## Purpose

Turn four frequently embedded formats or languages into explicit, bounded subsystems rather than treating them as file extensions:

| Surface | Reaper subsystem | Native slice in v1 | Deliberate boundary |
|---|---|---|---|
| JSON | Structured-data intake and validation | Strict UTF-8 / RFC 8259 syntax validator with byte, token and nesting budgets | No DOM allocation, canonical JSON writer or JSON Schema engine in this slice |
| HTML | Safe document-fragment intake and render preparation | Allowlisted fragment parser and escaping sanitizer | Not a full HTML5 tokenizer/tree builder; script, style, custom elements and unknown attributes are rejected |
| SQL | Relational query planning and storage adapter boundary | Parameterized, single-table, read-only SELECT planner | No SQL execution, schema catalog, joins, aggregates, transactions or vendor dialect compatibility |
| Malbolge | Isolated esoteric-language virtual machine | Strict loader and exact 3^10-memory interpreter with step/output budgets | Opaque VM boundary; no rewrite into ordinary Reaper arithmetic or claim of general LLVM/native lowering |

The native APIs are allocation-free. Caller-owned buffers, budgets, callbacks and error records make resource ownership and failure behavior explicit.

## Architecture

    .rpr policy and application orchestration
                     |
                     v
          Format Fabric admission
           |      |      |      |
           v      v      v      v
          JSON   HTML   SQL  Malbolge
           |      |      |      |
           v      v      v      v
        typed    safe   SQL     opaque
        values  markup  plan    VM state
           \      |      |      /
            \-----+------+-----/
                     |
                     v
          VHS-IR v2 adapter boundary
                     |
             verified target/runtime
                     |
                     v
                DABI64 / native host
                     |
              DAK capability broker

format_fabric_policy.rpr is the Reaper-side policy owner. It admits only the versioned operation for each format and requires a granted capability before Malbolge execution. The C17 implementation owns bounded parsing/VM mechanics, not product policy or OS privileges.

## Semantic and IR rules

- JSON becomes typed data only after strict parsing and the consumer's schema/type checks. Duplicate-key policy and canonical serialization are separate contracts.
- HTML is not automatically trusted because it parsed. This v1 fragment profile rejects unknown tags and attributes and only permits explicit https or mailto links.
- SQL values remain positional parameters. Identifiers are parsed as identifiers, not interpolated string fragments. The parser emits a read-only plan; a storage adapter owns schema, transaction, collation and execution semantics.
- Malbolge keeps its self-modifying memory, exact instruction dispatch, input/output effects and step budget. It must be represented as an opaque foreign operation in VHS-IR unless a future IR extension can preserve the complete machine semantics.
- Unsupported constructs are rejected. There is no silent fallback from SQL to string concatenation, HTML to trusted markup, or Malbolge to approximate instructions.

## VHS-IR and compiler readiness

The machine-readable lowering contract is `language-fabric/v2/format-lowering.v1.json`. It records the intended `call.foreign` boundary, native symbol, declared FFI effect and required host capability for each format.

**This is a contract, not executable VHS-IR support.** The current `reaper/vhs_ir_v2.py` reference profile accepts only `const.int`, `const.bool`, `value.copy` and `arith.add.checked`; it does not yet execute `call.foreign` or format intrinsics. The format-fabric library is a native C17 subsystem and DAK can link it as a host library, but the compiler does not yet lower source-level format calls into verified IR or DABI64 machine code.

The next compiler gate is to add a typed foreign-call verifier and reference executor path with explicit signature, ownership, effect and capability validation, then add DABI64 backend support and differential tests. Until all of those gates pass, the registry keeps `native_aot_lowering=false` and each format remains `contract-only` at the IR boundary.

## Native ABI

Header: include/reaper/format_fabric.h  
Implementation: src/format_fabric.c  
Tests: tests/test_format_fabric.c  
CMake target: reaper_format_fabric

JSON validation has explicit byte/token/depth limits. HTML sanitization supports a sizing pass and does not modify a too-small output buffer. SQL planning accepts only a narrow parameterized SELECT grammar and writes its plan only after complete validation. Malbolge uses caller-owned VM state and explicit input/output callbacks; it has no file, process, network or device access of its own.

## DAK integration boundary

DAK owns OS-specific service policy, application integration, storage providers, process isolation and native capability enforcement. It may consume this ABI through a DAK-owned broker, but must not copy the compiler, merge grammars or turn a reference policy into kernel authority.

The intended DAK services are:
- structured-data service for manifests, configuration and state snapshots;
- safe markup service for help panels and application surfaces;
- read-only SQL planner feeding a separately qualified storage provider;
- Malbolge compatibility application running only inside a bounded user-space process with explicit I/O capabilities.

The current DAK kernel does not provide a complete process/syscall isolation service. Therefore these are host-service integration boundaries until the DAK process and capability providers are independently qualified.

## Verification

The native CTest target covers valid and malformed JSON, escaped Unicode surrogate pairs, depth/size limits, safe and rejected HTML, HTML output sizing, read-only SQL planning and denial of literals/multi-statement injection, the Malbolge 42 conformance program, malformed source and deterministic step exhaustion.

A successful host test does not prove a DAK kernel sandbox, HTML5 parity, SQL engine compatibility or general Reaper native-AOT parity.
