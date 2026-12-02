# GodRa Interoperability Contract

**Contract:** GDX/1  
**Language:** GodRa 0.2.0  
**Canonical specification:** GODRA_LANGUAGE_SPEC.md  
**Participants:** Reaper (C17) and Pytyliki (C11)

## 1. Purpose

GodRa is the shared mathematical near-language between Reaper and Pytyliki. It provides one portable source syntax and a deterministic source-exchange envelope. Each project keeps its native implementation and internal representation.

- Reaper owns the canonical language and maps supported GodRa constructs into the Reaper IR.
- Pytyliki validates the same source and maps supported numeric/model constructs to its own C11 domain APIs.
- The two implementations must accept and reject the same source corpus.
- A feature that is unavailable on one side must be reported as unsupported, not approximated silently.

This first integration establishes source-level interoperability and a versioned transport container. It does **not** claim that the complete Reaper IR and all Pytyliki subsystems already share a common executable AST or runtime.

## 2. GDX/1 envelope

A .gdx file is a fixed 16-byte header followed by the UTF-8 bytes of exactly one .gdr source document. The payload has no terminating NUL byte.

All integer fields are unsigned and little-endian, independent of the host CPU and compiler.

| Offset | Width | Field | Required value / meaning |
|---:|---:|---|---|
| 0 | 4 | Magic | ASCII GDRX |
| 4 | 2 | Major | 1 |
| 6 | 2 | Minor | 0 |
| 8 | 4 | Payload length | Number of UTF-8 source containers with ASCII-only syntax tokens and identifiers |
| 12 | 4 | CRC32 | CRC-32/ISO-HDLC over payload only |
| 16 | N | Payload | UTF-8 GodRa source |

The CRC uses the reflected polynomial 0xEDB88320, initial value 0xFFFFFFFF, and final XOR 0xFFFFFFFF. It detects accidental corruption; it is not a cryptographic authenticity mechanism.

Limits:

- Payload must be non-empty and no larger than 2 MiB.
- Total envelope length must equal 16 + payload_length; trailing bytes are rejected.
- Embedded NUL bytes are rejected.
- Payload must pass the GodRa 0.1.0 syntax validator.
- Unknown major versions and newer minor versions are rejected.
- No platform-specific paths, native pointers, size_t, structure padding, timestamps or host-endian values occur in the envelope.

## 3. Public C API

Both projects expose the same functions and error shape:

- godra_check(source, error)
- godra_exchange_size(source_bytes)
- godra_exchange_encode(source, output, capacity, written, error)
- godra_exchange_validate(exchange, exchange_length, error)
- godra_exchange_decode(exchange, exchange_length, output, capacity, written, error)

The API uses caller-owned output buffers. It does not open files, access networks, inspect the host, or run programs. The CLI tools provide the optional file-reading layer.

## 4. Cross-platform rules

The core is written against standard C11 facilities and is compiled as C17 inside Reaper. It has no OS-specific source dependency.

The intended target matrix is:

| Platform | Architectures | Compiler family |
|---|---|---|
| Windows | x64, ARM64 | MSVC, clang-cl |
| Linux | x64, ARM64 | GCC, Clang |
| macOS | x64, ARM64 | Clang |

The current repository CI must be treated as evidence only for the platform/architecture jobs it actually runs. The matrix above is the portability target, not a claim that every combination is already continuously tested.

UTF-8 is the source encoding. ASCII classification is locale-independent. Identifiers compare as exact UTF-8 byte sequences; v0.1 performs no implicit Unicode normalization or locale-sensitive folding. Source line and column diagnostics use one-based line and Unicode code-point column.

## 5. Adapter boundary

A later GodRa typed-IR contract will standardize the semantic nodes and type identifiers exchanged by the two native adapters. Until that contract is versioned:

- the .gdr source and .gdx envelope are the authoritative cross-project interchange;
- Reaper lowering remains an adapter task, not an assumed parser side effect;
- Pytyliki numerical calls remain explicit and typed; a finite computed result is not a universal proof;
- ⊢ creates a proof obligation and must never be rendered as “proved” by syntax validation alone;
- Nijenhuis and Haantjes torsions, Poisson compatibility, Lax equations and spectral conditions remain distinct mathematical contracts with explicit hypotheses.

## 6. Conformance

Each repository carries the same GodRa positive/negative C test corpus, including:

- single ASCII surface;
- malformed UTF-8;
- missing delimiters and expressions;
- duplicate bindings;
- bounded repetition limits;
- Unicode source positions;
- GDX round-trip, checksum corruption, bad magic and length validation.

A release candidate is conformant only when both repositories pass their focused GodRa tests and their full available CTest suites. Cross-platform claims must name the CI jobs actually completed.
