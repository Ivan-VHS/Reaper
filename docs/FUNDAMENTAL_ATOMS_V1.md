# Fundamental Atoms 136 v1

This repository mirrors the canonical **Fundamental Atoms 136** registry. The machine-readable source is `fundamental_atoms.v1.json`.

## Model

An atom is the smallest independently typed and versioned engineering concept in this catalog. It is not a claim that buses, cache lines, records, or other listed concepts are physically indivisible.

| Domain | Ordinals | Purpose |
|---|---:|---|
| Hardware Fabric | 001–060 | Hardware state, timing, interconnect, memory, execution structures and signal integrity |
| Binary Semantics | 061–100 | Bit-level arithmetic, number formats, encoding, checksums, entropy, time and text |
| Compiler & Runtime Atoms | 101–136 | Lexical, source, symbol, type, SSA, register-allocation, object-file and OS-runtime metadata |

## Execution boundary

- Hardware Fabric entries are **models, observations, and adapter contracts**. The catalog does not access or control physical transistors, voltages, buses, JTAG, memory controllers, or thermal sensors.
- Binary Semantics entries define portable representation rules. Only the operations exposed by the local native module are executable; a registry entry alone is not an implementation.
- Compiler/runtime entries are typed metadata or host handles. A file descriptor, inode, syscall number, or futex word is not portable authority and must be validated by its host adapter.
- Unknown IDs, out-of-range bit offsets, malformed UTF sequences, integer overflow, and unterminated variable-length prefixes must fail closed.

## Native primitive surface

The initial executable subset covers checked bitfield masks/extraction, width-bounded rotate, population count, leading/trailing zero count, byte swap, strict UTF-8 validation, and bounded VLQ/unsigned-varint decoding. The same test vectors are used across language implementations.

## Integration

- **Reaper:** language-facing reference API and C17 native primitive surface.
- **Pytyliki:** C11 native mechanism and ABI-safe checked operations.
- **Oplag:** static compile-time catalog access; this does not authorize provisioning, driver loading, native library loading, or remote execution.
- **Ventu:** C++20 bootstrap support for typed atom values; it does not claim that a complete `.vnt` lexer/parser/runtime already exists.

## Versioning

IDs and ordinals are stable within v1. Additive entries require a new versioned catalog revision and explicit conformance fixtures. Renaming or changing the meaning of an ID requires a migration record; do not silently reuse an ID.
