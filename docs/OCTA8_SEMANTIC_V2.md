# OCTA-8 Structured Semantic Companion v2

Status: **implemented in the Reaper Python reference runtime**. The v1 envelope remains supported without a wire-format change.

## Purpose

OCTA-8 v1 is the compact portable value envelope already used by the ecosystem. V2 keeps JSON as the interoperable transport and adds information that plain JSON cannot preserve reliably: fixed-width integers, exact decimals, temporal values, UUID/URI, sets, references, stable node IDs and per-node annotations.

V2 is additive, not a replacement for v1. A consumer that only understands the v1 schema must continue to receive v1 envelopes. A v2 consumer must declare that capability explicitly. Never silently send v2 to a v1-only peer.

## Envelope

A v2 document contains a schema identifier, optional document metadata and one typed root node. Each node has kind and value, with optional type refinement, metadata and stable ID.

Supported kinds: null, boolean, integer, number, text, bytes, sequence, record, decimal, date, datetime, duration, uuid, uri, set, ref and enum.

Integer refinements: i8/u8/i16/u16/i32/u32/i64/u64. Number refinements: f32/f64. The default integer is signed i64; the default number is f64.

- decimal: canonical fixed-point text. Float inputs are rejected; use Decimal or exact decimal text.
- date: ISO calendar date.
- datetime: ISO-8601/RFC-3339 timestamp with an explicit timezone offset.
- duration: bounded ISO-8601 duration form.
- uuid: canonical lowercase UUID text.
- uri: bounded URI/IRI reference text.
- set: unique scalar nodes in canonical order.
- ref: internal JSON Pointer fragment, stable node ID, or external URI reference.
- enum: member name, with qualified enum type retained in metadata when known.

## Metadata and references

Node metadata is JSON-compatible annotation data and never changes the domain value. Common keys include unit, desc, precision, scale, rounding, conf, pii, source, computed and version. Metadata cannot contain runtime objects, executable values or non-finite numbers.

Node IDs must be unique. @id references must resolve inside the same document. # references use JSON Pointer escaping (~0 and ~1) and must resolve inside root. External URI references are retained but are not fetched or dereferenced. Cyclic host-language containers are rejected; explicit ref nodes represent graph edges.

## JSON bridge

The projection function emits a regular JSON data value and a $octa8 companion block containing schema, document metadata, type paths, annotations and node IDs. The inverse function reconstructs the typed envelope. Large integers and decimals are represented as strings in the JSON projection with their exact types in the companion; bytes are canonical base64. Discarding $octa8 is an explicit lossy operation.

## Determinism and limits

Records are serialized with sorted UTF-8 keys. Sets are unique and canonically sorted. The digest hashes the validated compact sorted-key UTF-8 JSON envelope with SHA-256. This is deterministic for this Python reference implementation; it is not a claim of RFC 8785 cross-language canonicalization or a canonical binary codec. Cross-runtime digest equality requires shared golden vectors.

The reference runtime enforces 64 levels of nesting, 100,000 aggregate nodes, 1 MiB UTF-8 text, 16 MiB byte values, 4 KiB URIs, 64 KiB node/document metadata, and bounded annotation depth/items. Invalid, oversized, non-finite, overflowing, dangling-reference or ambiguous typed data is rejected.

## Reaper API

The runtime exposes:

- octa8_v2_pack(value[, doc]), octa8_v2_unpack(envelope), octa8_v2_validate(envelope)
- octa8_v2_digest(envelope), octa8_v2_map(envelope, function)
- octa8_v2_to_json(envelope), octa8_v2_from_json(document[, companion])
- octa8_typed(type_name, value[, meta[, node_id]]), octa8_annotate(value, meta[, node_id]), octa8_ref(target)

The v1 API and schema are unchanged. The v2 JSON Schema is schemas/octa8.v2.schema.json. Runtime-only invariants such as aggregate budgets, uniqueness, reference resolution and canonical ordering are checked by the implementation and tests.

## Implementation boundary

This release implements the v2 typed envelope, reference-runtime codec, JSON sidecar bridge, validator and digest. It does **not** yet implement a separate .sjd text grammar, canonical binary representation, streaming codec or native C17 parser/serializer. Do not claim those capabilities until corresponding native adapters and cross-runtime conformance tests exist. Existing Pytyliki, OPlague and VentuSample integrations may remain on v1 until their adapters are implemented and verified.
