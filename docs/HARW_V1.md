# HARW v1 — Reaper-native data and event stream format

**Contract ID:** `reaper.harw/v1`  
**Status:** `specified / native framing implemented`  
**Owner:** Reaper language, compiler and runtime  
**Canonical extension:** `.harw`  
**Native implementation:** C17 stream reader/writer and verifier  
**Compatibility:** JSON and JSONL import/export adapters  
**Date:** 2026-12-02

## 1. Purpose

HARW is Reaper's versioned value and stream format. It is designed to replace JSON as the canonical first-party data representation while also covering event-stream, graph, telemetry and append-only journal use cases commonly represented by JSONL plus application-specific conventions.

HARW is not a transport protocol, database engine, compiler IR or schema registry. It defines a portable value model and a framed stream. Reaper runtime services may provide indexes, storage, compression, queries and adapters on top of that contract without changing the meaning of a HARW value.

A stream has two layers:

1. **Value layer** — JSON-compatible values plus explicit typed scalars, dictionary references and graph references.
2. **Record layer** — append-only records with sequence numbers, timestamps, channels, identity, causal parent, schema version, context epoch, byte length and CRC32C.

A single `.harw` file can contain one `doc` record or an evolving sequence of `event`, `schema`, `dict`, `link`, `window`, `checkpoint`, `block` and transaction records.

## 2. Design invariants

| Invariant | Contract |
|---|---|
| JSON coverage | `null`, booleans, exact decimal numbers, strings, arrays and objects are representable |
| Typed extension | Fixed-width integers, floats, decimals, bytes, time, duration, UUID and references have explicit types |
| Append safety | A new complete record does not rewrite prior records |
| Frame isolation | A payload is length-delimited; payload newlines are data, not record boundaries |
| Tail recovery | A truncated final frame does not invalidate earlier complete frames |
| Integrity | CRC32C covers the canonical metadata prefix and payload |
| Ordering | Sequence numbers strictly increase; they need not be contiguous |
| Evolution | Schema and dictionary state advances through an explicit context epoch |
| Graph identity | Records have stable IDs and a primary parent; `link` records express additional edges |
| Determinism | Canonical value encoding and canonical hashes are versioned separately from display formatting |
| Bounded execution | Parsers, readers, indexes and decompression enforce explicit byte, depth, entry and time limits |
| Interoperability | JSON/JSONL conversion is explicit and reports values that cannot be represented losslessly |

HARW does not promise an arbitrary compression ratio. Dictionary references reduce repeated names only when the stream actually reuses them; benchmarks must measure representative repositories and telemetry before making a numeric efficiency claim.

## 3. Stream framing

### 3.1. File prologue

A text HARW v1 stream begins with exactly seven ASCII bytes: the literal `HARW/1` followed by LF. A byte-order mark, alternative newline in the prologue or implicit encoding detection is not permitted. The stream is UTF-8.

### 3.2. Record frame

Each record has one ASCII header line, an exact number of UTF-8 payload bytes, and one framing LF byte:

```text
@<seq> <kind> <ts_ns|-> <channel|-> <id|-> <parent|-> <schema|->
 <epoch> <payload_bytes> <crc32c>
<payload: exactly payload_bytes UTF-8 bytes>
<one LF framing byte>
```

The header is physically one line. The line break above is only for documentation; implementations MUST NOT wrap a header.

| Field | Meaning |
|---|---|
| `seq` | Positive unsigned 64-bit stream sequence; strictly greater than the previous complete record |
| `kind` | One of the registered record kinds in `4 |
| `ts_ns` | Unsigned 64-bit UTC Unix timestamp in nanoseconds, or `-` when no wall-clock timestamp is asserted |
| `channel` | Bounded ASCII channel token or `-`; dictionary-backed channel IDs are allowed |
| `id` | Stable record identifier token or `-` |
| `parent` | Primary causal/ownership parent identifier or `-` |
| `schema` | Schema identifier/version token or `-` |
| `epoch` | Unsigned 32-bit context epoch; it may stay equal or increase, never decrease |
| `payload_bytes` | Positive decimal byte count, not character count |
| `crc32c` | Eight hexadecimal digits containing the CRC32C checksum |

Header numbers use canonical decimal notation: no leading zeroes except the number zero itself. Header tokens are ASCII and contain no spaces. A token is at most 63 bytes and uses letters, digits, underscore, hyphen, dot, colon or slash. A single hyphen is the absent-value marker.

The payload may contain any number of LF bytes. A reader MUST consume exactly `payload_bytes` bytes before reading the required framing LF. It MUST NOT split a record by scanning for newlines inside the payload.

### 3.3. Integrity calculation

CRC32C uses the Castagnoli polynomial in reflected form (`0x82F63B78`), initial state `0xffffffff` and final XOR `0xffffffff`.

The checksum input is the exact header byte sequence from `@` through the single ASCII space immediately before the checksum, followed by one LF byte, followed by the payload bytes. The checksum field and the framing LF after the payload are excluded.

CRC32C detects accidental corruption; it is not an authentication mechanism. A trusted producer requiring authenticity MUST use a signed checkpoint or a separately versioned cryptographic integrity profile. A CRC match MUST NOT be treated as proof of origin.

### 3.4. Failure and recovery

A reader distinguishes clean EOF between records, a truncated header, a truncated payload, a missing or invalid payload terminator, a complete frame with a checksum mismatch, and an invalid header whose length cannot be trusted.

A truncated final record is an incomplete tail. The reader preserves every earlier complete record and reports the exact byte offset where the tail failed. A writer that encounters a partial write becomes poisoned and MUST NOT append another record until the incomplete tail has been truncated or repaired.

A checksum mismatch consumes a complete frame because its declared length remains trustworthy. The reader reports the damaged record and may continue at the next frame. An invalid header is terminal: without a trustworthy payload length, searching for an `@` byte inside arbitrary payload data is not safe recovery. A configured payload-size violation is also terminal and is rejected before reading the body, so a tiny reader limit cannot be bypassed by forcing it to scan an enormous frame.

## 4. Record kinds

| Kind | Role |
|---|---|
| `doc` | One self-contained document root; the direct JSON-document replacement |
| `event` | An event, telemetry sample or state transition |
| `dict` | Adds or revises compact dictionary entries |
| `schema` | Declares or evolves a named, versioned schema |
| `link` | Adds one or more directed graph edges between record IDs |
| `window` | Describes a bounded sequence/time window and its membership or reduction |
| `checkpoint` | Stores a self-contained snapshot of active context for random attachment |
| `block` | Stores an independently decodable compressed group of records |
| `tombstone` | Marks a prior logical record as retracted without rewriting history |
| `begin` | Begins a logical transaction |
| `commit` | Commits a transaction and identifies its final included sequence |
| `abort` | Aborts a transaction while preserving its audit trail |

Unknown kinds are rejected in the v1 core. Vendor extensions require a registered extension profile and a new compatibility declaration; readers must never guess the semantics of an unknown kind.

## 5. Value layer

### 5.1. JSON-complete base values

HARW represents all six JSON value categories: `null`, booleans, decimal number literals, UTF-8 strings, ordered arrays and objects.

Arrays preserve order. Objects have string keys. Bare identifier keys are a compact spelling for valid ASCII identifiers; quoted keys preserve arbitrary Unicode text. Duplicate keys are invalid after dictionary references are resolved. Object insertion order is preserved for presentation, while canonical encoding orders keys by their UTF-8 byte sequence.

Strings use JSON-compatible escapes for quotes, backslash and control characters, plus a Reaper Unicode scalar escape written as backslash-u followed by braces and a hexadecimal scalar. Raw payload text must be valid UTF-8 and cannot contain an unescaped NUL byte. Unicode normalization is never silently applied: distinct scalar sequences remain distinct strings and keys.

Number literals preserve their exact decimal value and source lexeme. An implementation MUST NOT silently round a large integer through binary floating point. Exact decimal conversion is required when importing or exporting JSON.

### 5.2. Typed values

Typed constructors extend the base model without encoding types as application-specific object conventions:

```text
i8(-12)       u16(65000)       i64(-9000000000)
u64(184467)   f32(0.5)         f64(0.125)
dec("12.3400")
bytes("SGVsbG8") 
uuid("018f6f3b-8b3a-7a1c-9d7a-a72d57d2b612")
time("2026-12-02T12:00:00Z")
duration("250ms")
ref("event-1042")
```

The constructor is part of the value type, not a normal function call. Its argument must satisfy the declared representation, range and canonical spelling. Non-finite floating-point values, if enabled by a profile, are explicit typed values and are never emitted as untagged JSON numbers.

### 5.3. Dictionaries and schemas

A `dict` payload declares stable integer-to-string entries. The native context loader accepts the canonical v1 shape `{entries:[{id:17,value:"device"},...]}`; each entry has exactly one unsigned 32-bit `id` and one UTF-8 `value`. IDs are immutable within the context and duplicate declarations are rejected. A reference such as `$17` resolves to the dictionary entry with ID 17 in the active context epoch. Dictionary IDs are canonical unsigned 32-bit decimal integers. Dictionary references are legal as object keys and values. An unresolved reference is a validation error, not a literal string.

A `schema` payload declares a stable schema ID, version, field set, types, optionality, defaults and constraints. The native v1 loader accepts `{id:"cpu.sample",version:1,allow_unknown_fields:false,fields:[{name:"cpu",type:"number",required:true}]}`; field `type` is one of `null`, `boolean`, `number`, `string`, `array`, `object` or `typed`. A typed field also supplies a `constructor` such as `f64`. Schema evolution is additive by default. A breaking change requires a new major schema identity or an explicit migration descriptor. Readers preserve unknown fields when the schema policy permits them; they do not reinterpret an unknown field as a known field based on position.

Each dictionary or schema change advances the context epoch. An event references the epoch under which it was encoded. A stream reader may parse records sequentially while retaining only the active context, rather than retaining all historical dictionaries and schemas.

### 5.4. Graph model

Every record may have an `id` and one `parent`. A `link` record expresses additional typed directed edges:

```text
{
  edges: [
    {from: "event-1042", to: "event-1043", relation: "caused_by"},
    {from: "event-1043", to: "task-88", relation: "scheduled"}
  ]
}
```

The core relation vocabulary includes `caused_by`, `derived_from`, `depends_on`, `supersedes`, `cancels`, `owns` and `observed_by`. Application profiles may define additional relation IDs. A graph edge does not imply that either endpoint is still active; tombstones and transaction state remain separate facts.

## 6. Context, checkpoints and random access

A context epoch identifies the exact active dictionary/schema state used to encode following records. Epoch changes are monotonic. A checkpoint contains a self-contained snapshot of all active context plus the sequence and byte offset from which a reader can continue.

A reader attaching at an arbitrary byte offset MUST first obtain a valid checkpoint or an equivalent externally verified context snapshot. It must not assume that the preceding declarations are available.

A rebuildable sidecar index uses the proposed `.hidx` extension and records checkpoint byte offsets, sequence and timestamp ranges, channel and schema filters, record IDs and parent IDs, and block boundaries/codecs.

The index is an acceleration structure, never the source of truth. A missing or stale index can always be rebuilt by scanning the HARW stream.

## 7. Blocks, compression and windows

A `block` record is an independently decodable group. Its descriptor declares codec, compressed size, uncompressed size, member sequence range and a digest of the uncompressed data. The decoder enforces both compressed and uncompressed limits before allocation. A block is either accepted as a complete unit or rejected; partial decompression is never exposed as a valid record sequence.

Codec availability is negotiated by the reader. A base HARW implementation can preserve or skip a block only when its declared length and checksum are valid; it must not pretend that compressed members were verified without decoding them.

A `window` record declares a finite sequence/time range, membership policy, lateness bound, watermark and reduction semantics. Event time and arrival sequence are distinct: late and out-of-order telemetry is legal and must not be silently reordered in the source log.

## 8. Canonicalization and hashes

HARW defines separate versioned operations:

- **Display encoding** — readable formatting; whitespace and indentation may vary.
- **Canonical value encoding** — deterministic key order, number normalization, escapes and typed constructor spelling.
- **Record integrity** — CRC32C over the frame metadata prefix and payload.
- **Semantic digest** — a cryptographic digest over the canonical typed value and schema identity.
- **Stream checkpoint digest** — a cryptographic digest over checkpoint context and the covered record range.

A CRC32C value is never substituted for a semantic digest. Changing display whitespace must not change the semantic digest; changing a schema identity or typed value must.

## 9. JSON and JSONL migration

| Source | HARW mapping |
|---|---|
| One JSON document | One `doc` record whose payload is the equivalent HARW value |
| JSONL stream | One `event` or `doc` record per input line, preserving source order |
| Repeated JSON property names | Dictionary entries plus references, when the dictionary is available and beneficial |
| JSON Schema | A versioned HARW `schema` record plus an adapter for supported constraints |
| JSON Pointer-like path | Typed path query over the HARW value tree |
| JSON number | Exact decimal value; no automatic float rounding |
| JSON object/array | HARW object/array with the same logical shape |

Export to JSON is lossless only for the JSON base-value subset. An exporter MUST report typed values that JSON cannot represent and require an explicit conversion policy. It MUST NOT silently stringify typed numbers, timestamps, bytes or references.

Duplicate-key JSON input is ambiguous across existing parsers. The importer must use a declared policy: reject duplicates by default; optionally preserve the original source as an uninterpreted payload for forensic migration. It must not silently choose first-wins or last-wins.

The existing AST JSON writer is a compiler-debug output surface, not a general persistence contract. HARW becomes the canonical data and event format; diagnostic compatibility output may remain available during migration.

## 10. Reaper integration

Reaper owns the value semantics, grammar, schema rules, diagnostics, canonicalization, compatibility adapters and conformance corpus. Native C17 provides bounded framing and storage primitives. Pytyliki may provide separately versioned low-level acceleration through its native ABI; it does not define HARW semantics and does not parse `.rpr`.

The intended Reaper-facing operations are:

```text
harw.open(path, limits)
harw.read(stream) -> Result<Record, HarwError>
harw.append(stream, record)
harw.flush(stream)
harw.verify(stream) -> VerificationReport
harw.checkpoint(stream)
harw.index(stream) -> HarwIndex
harw.seek(index, query) -> RecordCursor
harw.query(stream, predicate)
harw.graph(stream, relation_filter)
harw.window(stream, window_spec)
harw.import_json(source, policy)
harw.export_json(source, policy)
```

These names describe the target standard-library surface. They are not a claim that all operations are already registered or executable.

The .rpr integration direction is:

- Reaper parser/type checker recognizes HARW literals and typed values.
- Typed HARW values lower to the existing verified Reaper IR through a versioned data ABI.
- The native C17 library handles bounded byte framing and CRC verification.
- VM and native paths share the same value and error contracts.
- No Python reference runtime is required for production HARW reads or writes.

## 11. Native implementation status

| Component | Status in this change |
|---|---|
| Versioned prologue and length-delimited frame writer | Implemented in C17 |
| Bounded streaming reader | Implemented in C17 |
| CRC32C over metadata prefix and payload | Implemented in C17 |
| UTF-8 validation for text payloads | Implemented in C17 |
| Strict sequence/context-epoch monotonicity | Implemented in C17 |
| Checksum failure continuation and truncated-tail reporting | Implemented in C17 |
| Small-buffer and maximum-record boundaries | Implemented in C17 |
| `reaper-harw verify FILE`, `verify-values`, `value-check`, `value-json`, `import-json`, `export-json`, `import-jsonl` and `export-jsonl` CLI | Implemented in C17 |
| HARW value parser and bounded typed value tree | Implemented in C17 for JSON base values, typed scalar constructors and dictionary-reference values |
| Epoch-scoped dictionary, immutable IDs and transactional reference resolution | Implemented in C17, including loading stream `dict` records |
| Versioned schema registry, object validation and additive evolution | Implemented in C17, including loading stream `schema` records and automatic validation of `doc/event` payloads |
| Checkpoint restore and sidecar index | Specified; not yet implemented |
| Graph/window/transaction semantic validator | Specified; not yet implemented |
| Independent compression codecs | Specified; not yet implemented |
| Canonical HARW value writer and lossless base-value JSON writer | Implemented in C17 |
| Strict JSON document import/export and JSONL stream import/export | Implemented in C17 CLI; JSONL round-trip and transactional-failure fixtures are wired to CTest |
| Reaper stdlib bindings and typed-IR lowering | Specified; not yet implemented |

The C17 reader/writer validates framing, metadata ordering, UTF-8 payload bytes and checksums. The C17 value parser handles JSON base values, bare identifier keys, line comments, quoted Unicode strings and escapes, exact decimal lexemes, bounded nesting and object width, typed scalar constructors, and dictionary-reference notation in both object keys and values. Strict JSON mode rejects HARW-only syntax. The compact HARW writer emits deterministic key order; the JSON writer refuses HARW-only values before producing output. The CLI provides transactional single-document JSON import/export and JSONL stream import/export. JSONL export currently accepts only `doc`/`event` records whose payloads remain in the JSON-compatible subset; single-document export requires exactly one `doc` record. The C17 stream context loads bounded dictionary declarations and versioned schema descriptors from `dict/schema` records in sequence. Dictionary IDs are immutable; key and value references resolve transactionally, with collision detection. Schema-bound `doc/event` records are checked against the active schema. Evolution rejects removal or mutation of existing fields and only permits newly added optional fields. The current registry is in-memory and stream-local; checkpoint restoration and persistent indexes remain unimplemented. Graph/window/transaction semantics, compression codecs and Reaper language/IR bindings remain unimplemented. The feature therefore remains `PARTIAL` until those components and their conformance suites are implemented.

## 12. Security and resource contract

- Bound header bytes, token bytes, record bytes, nesting depth, object entries, dictionary size and schema size. The current value parser enforces 16 MiB source bytes, 262,144 nodes, depth 128, 512 fields per object and unsigned 32-bit dictionary IDs.
- Reject integer overflow before allocation, pointer arithmetic or file-offset calculation.
- Treat CRC mismatch, malformed UTF-8, unresolved dictionary references and invalid schema transitions as explicit errors.
- Never execute payload content, schema defaults or extension handlers as code.
- Apply capability checks to filesystem access, compression codecs, network transports and index persistence.
- Bound decompressed bytes independently from compressed bytes; reject expansion beyond the declared budget.
- Keep producer identity and signatures separate from CRC integrity.
- Preserve provenance when importing data from external JSON/JSONL sources.

## 13. Conformance gates

The v1 corpus must include:
1. All JSON base values and round-trip import/export cases.
2. Typed integer boundaries, exact decimals and invalid typed constructors.
3. UTF-8, escape, duplicate-key and canonicalization cases.
4. Length-prefix boundaries, multiline payloads and embedded NUL rejection.
5. CRC32C known vectors, header mutation and payload mutation.
6. Complete record followed by truncated header/payload/trailer.
7. Checksum failure followed by a valid later record.
8. Monotonic sequence and context-epoch violations.
9. Dictionary/schema evolution and checkpoint attachment.
10. Graph edges, tombstones, transaction commit/abort and windows.
11. Block codec limits and decompression bombs.
12. Deterministic reference/VM/native differential cases.

A behavior is `DONE` only when the normative contract, implementation, positive and negative fixtures, diagnostics, bounded-resource tests and CI all agree. Naming a capability in a registry or this specification does not make it implemented.
