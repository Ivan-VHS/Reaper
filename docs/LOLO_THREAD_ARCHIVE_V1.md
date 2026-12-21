# LoLo Thread Archive v1

**Contract:** reaper.lolo.thread-archive/v1  
**Event contract:** reaper.lolo.thread-event/v1  
**Implementation language:** Reaper (.rpr)  
**Canonical event/value substrate:** HARW v1 (.harw)  
**Status:** partial — deterministic domain validators and versioned JSON Schema are added; durable archive storage and source import adapters are not yet implemented.

## Purpose

LoLo models a conversation thread as a graph of messages and branches, not a flat transcript. Each message retains its role, channel, source order, timestamps, parent relationship, ordered content parts, attachment references and provenance.

The archive preserves source semantics rather than only rendered text. It must retain available roles and channels, timestamps, parent relationships, alternate branches, tool calls/results, multimodal boundaries, attachment metadata, unknown source fields and import provenance. It must not invent information absent from the export.

This contract defines the data model and deterministic policy surface. It does not claim that every export format can already be parsed, that HARW storage is wired into LoLo, or that any private conversation has already been imported.

## Architecture

~~~text
local export
  -> explicit user consent
  -> bounded source preflight and digest verification
  -> immutable raw-source snapshot
  -> source-specific parser
  -> normalized thread/message graph
  -> Reaper domain validation
  -> HARW append journal + content-addressed attachment blobs
  -> rebuildable index and branch-aware query projection
~~~

Reaper owns normalized contracts, import admission, lifecycle rules, generation checks and diagnostics. HARW supplies typed values, append-only records, graph links and checkpoints; it is not itself a database or search engine. A host storage adapter owns local I/O, atomic commit, recovery, locks and blob persistence. Source adapters parse one declared format at a time, preserve unknown fields and never execute imported content. DAK/LoLo UI obtains consent and displays provenance.

This change adds no public HTTP endpoint, remote sync, message sending, process launch or ambient filesystem access.

## Canonical Reaper record layouts

The current executable Reaper source slice uses bounded positional lists. The JSON Schema provides the named serialized representation.

| Record | Positional fields |
|---|---|
| Thread | id, title, created_at, updated_at, state, root_message_ids, participant_ids, source_ref, generation, metadata_ref |
| Message | id, thread_id, parent_message_id, branch_id, sequence, role, channel, recipient, created_at, updated_at, status, content_parts, attachment_ids, source_ref, metadata_ref |
| Content part | id, kind, mime_type, text_value, attachment_ref, source_ref, ordinal, metadata_ref |
| Attachment | id, thread_id, message_id, filename, mime_type, byte_length, sha256, blob_ref, source_ref, state |
| Import manifest | id, provider, format, source_digest, thread_count, message_count, attachment_count, user_consent, integrity_verified, state |

The Reaper validators check structure and bounded values. The JSON Schema imposes stricter lexical constraints, including hexadecimal SHA-256 spelling. The eventual storage boundary must validate both representations before commit.

## Thread and message graph

A thread owns one or more root messages. Each non-root message has one parent in the same thread. branch_id groups a coherent branch. Parent edges express ancestry; HARW link records may represent additional relations such as derived_from, tool_result_for, continues or alternate_branch_of.

Message sequence preserves source order and does not imply that every message is causally adjacent. Branches must not be flattened into one transcript. Messages must not be merged merely because visible text matches.

Roles are preserved as system, developer, user, assistant or tool. Channel is an independent value and remains unchanged; examples include analysis, final, commentary, summary, notification, tool or provider-specific channels. Unknown roles or channels require an explicit migration policy and must not silently be relabeled.

Messages retain timestamps and status: complete, in_progress, interrupted, failed, retracted or redacted. Missing timestamps remain missing or unverified in the source representation; importers must not invent values.

## Content parts and attachments

Content is an ordered list of parts. The v1 kinds are text, image, audio, video, file, structured, tool_call, tool_result, refusal and unknown. Each part may carry readable text, a typed payload or an attachment reference, and retains the provider's raw part object.

The importer must not replace a multimodal payload with a fabricated text description. Attachment bytes are stored separately from HARW records. The intended local blob key is content-addressed by SHA-256; filenames are metadata and never determine a filesystem path. Before an attachment is marked available, the adapter verifies byte length and digest, validates media type, enforces size limits and rejects path traversal or archive expansion beyond configured budgets. The blob store is planned, not implemented here.

## Provenance and unknown fields

Each source records provider, format, source digest, importer version, export timestamp when supplied, original source identity, source schema and integrity state. Normalized records point back to their source.

The raw source snapshot is immutable. Unknown fields remain in raw_source or a versioned extension map. Imported text, metadata, tool arguments and filenames are untrusted data; they are never interpreted as Reaper code, policy instructions, shell commands or executable plugins.

## HARW archive and mutation semantics

The intended archive writer uses HARW record kinds:

| HARW kind | Responsibility |
|---|---|
| begin | Begin an import or multi-record mutation |
| doc | Store a source manifest or checkpoint payload |
| event | Append a normalized lifecycle or message event |
| link | Add message/thread/attachment graph edges |
| tombstone | Retract an item without rewriting historical records |
| commit | Make a validated import visible as one logical unit |
| abort | Preserve the failed operation while leaving it uncommitted |
| checkpoint | Store a self-contained context snapshot |

HARW framing and CRC32C protect against accidental record corruption; CRC32C is not source authentication. Source and blob digests use SHA-256. A rebuildable .hidx sidecar may accelerate lookup but is never the source of truth.

Message edits append a new version pointing to the prior version. Retractions append a tombstone event. Archive/restore operations append lifecycle events. The archive never rewrites the original source snapshot or silently overwrites a newer generation.

## Import protocol

1. Accept only a user-selected local export and explicit consent for the chosen scope.
2. Enforce source-byte, entry-count, nesting, decompressed-byte, record-count and time budgets before full materialization.
3. Compute the source digest and record provider, format, importer version and integrity state.
4. Treat a retry with the same source identity and digest as a no-op; never duplicate threads, messages or blobs.
5. Stage raw source and normalized records under one transaction identity.
6. Preserve source order, branches, roles, channels, timestamps, part ordinals, tool calls/results and attachment relationships.
7. Verify schemas, parent-edge ownership, unique IDs, attachment lengths/digests and resource budgets.
8. Commit only when required validation passes; checkpoint and expose the new generation atomically.
9. On interruption, keep the import incomplete/aborted and recover from the last committed boundary. Never report a partial import as complete.

A changed source digest represents a new source version, not permission to destroy the prior import. Conflict resolution preserves both provenance records and requires an explicit decision.

Import states are staged, committed, aborted, unsupported, integrity_failed and budget_exceeded. The policy functions in threads.rpr deny missing consent, non-local sources, unsupported formats, integrity failures and budget violations before staging.

## Mutation, concurrency and pagination

Every state-changing request carries an operation identity and expected archive/thread generation. A mismatch returns STALE_GENERATION; the adapter must re-read state and re-evaluate instead of overwriting newer data. Mutations require a direct user-approved action. Pure reads and validation do not receive artificial idempotency state.

Only the declared local mutation vocabulary is admitted. A missing adapter returns unsupported_operation or unavailable; it must not silently fall back to a remote route. Page size is capped at 1000. Storage cursors must be opaque and bound to the same archive generation and query shape.

## Privacy boundary

- Default mode is local-first and read-only until the user explicitly starts a state-changing action.
- No source export or message body is committed to the public Reaper repository.
- Message content, tool arguments, access tokens and attachment bytes are excluded from operational logs.
- Network import, outbound delivery, remote sync and telemetry are outside this contract.
- Host storage access requires a narrow, versioned, least-privilege adapter.
- Encryption at rest, key recovery and multi-user access control are not claimed here.

## Status and acceptance

| Capability | Status in this increment |
|---|---|
| Reaper-native thread/message/part/attachment/import validators | Implemented in source; CI fixture added |
| Versioned archive and event schema | Specified |
| Import-admission, generation and local-mutation policy | Implemented as pure Reaper functions |
| HARW framing/value substrate | Existing native C17 capability; unchanged by this PR |
| LoLo HARW storage, atomic commit and recovery | Planned |
| Content-addressed attachment blob store | Planned |
| Export parsers and real archive import | Planned |
| Branch-aware search/index and DAK UI | Planned |

A persistent backend still needs tests for duplicate imports, concurrent writers, stale generations, partial writes, crash recovery, truncated HARW tails, blob hash mismatch, malformed archives, resource exhaustion and deterministic replay. A passing Reaper policy fixture does not prove durable storage or complete import.

This repository change contains contracts and executable policy only; it contains no private conversation content. A real archive requires an explicit user-supplied export.
