# Reaper Native Strict Domain Structs v1

**Contract:** `reaper.native.strict-domain/v1`  
**Status:** implemented C17 record layer; integration with domain services is incremental  
**Scope:** fixed-schema backend records for authentication, billing, subscriptions, queues, feature flags, audit and webhooks

## 1. Design decision

Use concrete C17 `struct` records for fixed domain contracts. Do not represent these records as `Map<Str, Any>`, linked hash tables, or untagged `void *` payloads.

This does **not** remove maps from the Reaper language or prohibit maps for genuinely dynamic user data. Dynamic language values and JSON documents remain dynamic at their explicit boundaries. The rule is narrower: a stable, known domain schema must have a statically declared C record.

The implementation is in:

- `include/reaper/strict_types_v1.h`
- `src/strict_types_v1.c`
- `tests/test_strict_types_v1.c`

## 2. Primitive and representation rules

- Integer fields use exact-width `int64_t` / `uint64_t` aliases.
- Booleans use C `bool`; they are never encoded as arbitrary integers in the public record model.
- Floating-point fields use `double` only when the domain requires them.
- Text and byte payloads use pointer-plus-length views: `rpr_str` and `rpr_bytes`.
- Every pointer-plus-length pair is a **borrowed view**. It does not allocate, copy, free, or extend the lifetime of the pointed-to memory.
- `rpr_option` is represented by a value tag. `RPR_VALUE_NONE` is the absence state; there is no second Boolean whose state can disagree with the tag.
- `rpr_result` carries one status code and a tagged value. `status.code == RPR_OK` is the only success condition.
- Domain functions return explicit status codes for invalid inputs, capability denials, missing resources and arithmetic overflow.

The structures are in-process C17 layouts. Pointer size, padding and alignment are target ABI properties. They are **not** a portable serialized format. Any file, IPC, network or cross-language representation must be a separate versioned serializer with explicit field order and byte order.

## 3. Domain record map

| Domain | Strict record types |
|---|---|
| Identity and authentication | `rpr_session`, `rpr_user` |
| Billing | `rpr_line_item`, `rpr_invoice_totals` |
| Subscription and quotas | `rpr_subscription`, `rpr_quota_check` |
| Queueing | `rpr_job`, `rpr_job_queue` |
| Runtime configuration | `rpr_feature_flag`, `rpr_maintenance_window` |
| Audit and webhooks | `rpr_audit_entry`, `rpr_webhook_envelope`, `rpr_webhook_subscription` |

All list-like fields have a pointer and a matching count. Separate collections have separate counts: blocked tenants, allowed tenants and allowed plans cannot share one ambiguous `allowed_count`.

A job payload is an `rpr_bytes` view, not an untyped pointer plus an unrelated size field. A queue borrows its backing array; the queue API copies the chosen record into caller-provided storage and never returns a pointer to a process-global static object.

## 4. Safety corrections applied to the supplied draft

The draft was directionally correct but several snippets were unsafe or inconsistent as production C17:

1. **Stack escape in email normalization.** Returning `buffer` from a function-local array leaves a dangling pointer. The implemented API writes into a caller-owned buffer and returns a view into that buffer.
2. **Ambiguous option/result state.** A Boolean presence flag and an untagged union can disagree. Values now have one explicit tag; results have one authoritative status code.
3. **Unchecked billing arithmetic.** Multiplication and addition can overflow signed C integers, which is undefined behavior. The implementation checks each arithmetic operation before evaluating the potentially overflowing expression and returns `RPR_ERR_OVERFLOW`.
4. **Shared feature-list count.** Tenant and plan lists have independent counts and are each validated.
5. **Static dequeue storage.** A static result object is not reentrant or thread-safe. Dequeue now copies the job to the caller's output parameter.
6. **Untyped task payload.** A byte view retains an explicit length and a well-defined borrowed-lifetime contract.
7. **Implicit pointer ownership.** String, byte and array views are explicitly borrowed. Callers must keep their storage alive for all records that refer to it.

The email helper is a conservative ASCII normalizer, not a complete RFC mailbox parser. It is intentionally not described as full email validation.

## 5. Checked arithmetic and domain behavior

The C17 leaf implements and tests:

- overflow-checked signed addition and multiplication;
- floor division with explicit division-by-zero and `INT64_MIN / -1` handling;
- prorated amount calculation with clamped used days;
- invoice totals using integer cents and basis points;
- session expiry and revocation checks;
- exact tenant-boundary comparison;
- priority queue dequeue with stable first-entry tie behavior;
- retry/dead-letter transition;
- independent tenant/plan feature allowlists;
- maintenance-window boundaries;
- webhook event allowlist checks.

The arithmetic API may return an overflow diagnostic when an intermediate multiplication exceeds i64 even if a mathematically reduced rational result would fit. That is intentional and deterministic for v1; it does not silently wrap or rely on compiler extensions such as `__int128`.

## 6. Runtime and parity boundary

The language-level backends remain distinct:

- Reference Runtime: Python tree-walk compatibility oracle.
- Bytecode VM: stack VM over the current canonical IR representation.
- Native C17: bounded AOT subset, not a drop-in implementation of every dynamic host feature.

The seven-scenario differential suite is recorded in `tests/fixtures/backend-parity-seven.v1.json`:

`hello`, `collections`, `control_flow`, `text_processing`, `modules`, `resource_reader`, and `device_audit`.

For each fixture, the suite compares the Reference Runtime and Bytecode VM using normalized status, value type/value, exact ordered output and observable output-file effects. For constructs outside the current native AOT subset, the Native C17 compiler must raise a source-located `NativeCompileError`; such a diagnostic is a fail-closed outcome, **not** a successful value-parity result.

The current AOT compiler does not yet support all features used by these seven examples (including module loading and resource/JSON host effects). The tests preserve that fact rather than coercing the native backend into a false pass. A future capability expansion must change the manifest, add positive native execution expectations, and prove value/type/error/output/effect parity for the newly supported cases.

## 7. Verification

The C record layer is connected to CMake as `reaper_strict_types_v1`. Its test executable is registered in CTest as `native-strict-domain-types-v1`. The seven-scenario differential harness is registered as `python-seven-scenario-backend-parity`.

A passing C header build proves that the declarations compile under the configured C17 compiler. It does not, by itself, prove memory lifetime, host security, serialization compatibility, or end-to-end SaaS service integration. Those require separate tests and contracts.
