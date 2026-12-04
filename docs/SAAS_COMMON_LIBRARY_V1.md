# Reaper SaaS Common Library v1

**Module:** `stdlib/saas_common.rpr`  
**Contract:** `reaper.saas-common-library/v1`  
**Status:** implemented in the Reaper reference tree-walk runtime and bytecode VM; not in the C17/native executable subset.

## Purpose and boundary

This module provides fifty deterministic, bounded helpers for common SaaS domain logic. It is a Reaper standard-library module, not a web server, database, identity provider, payment processor, distributed queue, or hosted security boundary.

The module has no ambient network, filesystem, process, clock, thread, or privileged host access. Timestamps, request counts, records, plans, allowlists, prices, and queue snapshots are supplied by the caller. Functions return updated values rather than connecting to external services. `merge_tenant_config` and `mark_job_failed` update the map value supplied to them through Reaper's explicit `map_alter` callback API; that mutation is local to the in-memory value and is not durable storage or a transaction across services.

The Python reference runtime and bytecode VM are the supported execution profiles for this release. The native C17 backend does not yet execute the full dynamic/list/map/closure surface used by this module. No native parity or production deployment claim is made.

## Import

```reaper
import "stdlib/saas_common.rpr" as saas

make candidate := saas["normalize_email"](" Alice@Example.COM ")
when result_is_ok(candidate) {
    emit result_value(candidate)
} otherwise {
    emit result_error(candidate)
}
```

The module is explicitly imported. Importing it grants no host capabilities.

## Public API

### 1. Validation and sanitization

| # | Function | Contract |
|---:|---|---|
| 01 | `normalize_email(raw_email)` | Trim and lowercase a basic email-like address; return `Ok(text)` or `Err(code)`. |
| 02 | `is_valid_slug(slug)` | Validate a 3–64 character lowercase slug with letters, digits and single hyphens. |
| 03 | `sanitize_text(raw_text)` | Escape `&`, `<`, `>`, double quotes and apostrophes for HTML text/attribute contexts; trims surrounding whitespace. |
| 04 | `is_strong_password(password)` | Baseline policy: at least 12 characters, mixed case and at least one digit. |
| 05 | `validate_required_fields(payload, required_keys)` | Return `Ok(payload)` or `Err(list_of_missing_keys)`. |
| 06 | `clamp_number(value, minimum, maximum)` | Clamp a numeric value to an inclusive range. |
| 07 | `normalize_phone(raw_phone)` | Remove common display separators while preserving a leading plus sign. |
| 08 | `is_valid_uuid_shape(raw_id)` | Validate 8-4-4-4-12 segment lengths only; does not validate hexadecimal digits or UUID version/variant. |

### 2. Authorization, sessions, RBAC and tenants

| # | Function | Contract |
|---:|---|---|
| 09 | `has_permission(user_roles, role_permissions, required_perm)` | Grant when any assigned role includes the permission or `*`. |
| 10 | `require_tenant_access(actor_tenant_id, resource_tenant_id, is_super_admin)` | Return `Ok(true)` for matching tenant IDs or the explicit super-admin bypass; otherwise `Err(code)`. |
| 11 | `is_session_active(session, now_epoch)` | True only when not revoked and expiry is strictly greater than the supplied epoch time. |
| 12 | `build_session_record(session_id, user_id, tenant_id, now_epoch, ttl_sec)` | Build a session map with absolute timestamps and `revoked=false`. |
| 13 | `mask_api_key(api_key)` | Retain four leading and trailing characters for long keys; mask short keys completely. |
| 14 | `is_ip_allowed(client_ip, allowlist)` | Match an explicit allowlist; an empty allowlist intentionally permits all. |
| 15 | `merge_user_permissions(roles, role_map)` | Stably deduplicate permissions gathered from assigned roles. |
| 16 | `can_impersonate(actor, target)` | Require a distinct target, support-admin actor and target not locked against impersonation. |

### 3. Billing, subscriptions, quotas and pricing

| # | Function | Contract |
|---:|---|---|
| 17 | `calculate_prorated_amount(monthly_cents, used_days, total_days)` | Calculate a floor-rounded integer-cent amount; non-positive day counts produce zero. |
| 18 | `apply_discount_cents(subtotal_cents, percent_off)` | Apply a percentage clamped to 0–100 using integer-cent arithmetic. |
| 19 | `calculate_tax_cents(amount_cents, tax_bps)` | Calculate tax in basis points (`10000 = 100%`) using integer cents. |
| 20 | `calculate_invoice_totals(line_items, discount_pct, tax_bps)` | Aggregate `{qty, unit_cents}` input maps and return subtotal, discount, taxable, tax and total cents. |
| 21 | `is_subscription_billable(subscription)` | Bill `active` and `past_due` subscriptions unless cancellation at period end is set. |
| 22 | `check_quota_usage(used, limit_value)` | Return an allowed/unlimited/remaining/overage map; any negative limit means unlimited. |
| 23 | `calculate_seat_upgrade_cost(current_seats, new_seats, seat_price_cents, days_left, cycle_days)` | Prorate only newly added seats. |
| 24 | `split_revenue_share(total_cents, weights)` | Allocate non-negative cents proportionally with deterministic largest-remainder rounding. |
| 25 | `format_currency_cents(cents, currency_code)` | Format signed integer cents with two decimal digits and an uppercased code. |

### 4. Rate limits, retries, queues and idempotency

| # | Function | Contract |
|---:|---|---|
| 26 | `check_rate_limit(bucket, now_epoch, max_requests, window_sec)` | Return a new fixed-window bucket and allow/deny result; it does not persist or synchronize the bucket. |
| 27 | `compute_backoff_ms(attempt, base_ms, max_ms)` | Calculate capped exponential delay, clamping exponent to 0–20. |
| 28 | `should_retry_status(http_status, attempt, max_attempts)` | Retry 429 and 5xx statuses while attempts remain. |
| 29 | `enqueue_job(queue, job_id, kind_name, payload, priority, now_epoch)` | Append a pending job record to the supplied list. |
| 30 | `dequeue_next_job(queue)` | Remove and return the highest-priority pending job; equal priorities retain original order. Non-pending jobs remain queued. |
| 31 | `mark_job_failed(job, error_msg, now_epoch, max_retries)` | Increment attempts, update error/time and set `retrying` or `dead_letter`. |
| 32 | `deduplicate_events(events, seen_ids)` | Retain first-seen non-empty event IDs and return the updated in-memory seen-ID list. |

### 5. Pagination, filtering, search and projection

| # | Function | Contract |
|---:|---|---|
| 33 | `paginate_items(items, page, page_size)` | One-based offset pagination with page size clamped to 1–500. |
| 34 | `build_cursor_page(items, cursor_index, limit_count)` | Index-based page; `next_cursor` is the next absolute index or `nothing`. |
| 35 | `filter_active_records(records)` | Exclude soft-deleted and archived records. |
| 36 | `search_records_by_query(records, field_name, query_text)` | Case-insensitive substring search in the named field. |
| 37 | `count_records_by_status(records)` | Count records by their status, defaulting missing status to `unknown`. |
| 38 | `pick_public_fields(record, allowed_keys)` | Copy only explicitly allowlisted fields into a new map. |
| 39 | `sort_records_by_field(records, field_name, descending)` | Sort records by a named field in ascending or descending order. |

### 6. Feature flags, configuration and experiments

| # | Function | Contract |
|---:|---|---|
| 40 | `is_feature_enabled(flag_config, tenant_id, user_plan)` | Require global enablement; blocked tenants always fail; configured tenant and plan allowlists are independently restrictive. |
| 41 | `assign_experiment_bucket(user_hash_num, variants)` | Deterministically choose a variant by integer modulo; empty variants return `nothing`. |
| 42 | `merge_tenant_config(default_config, tenant_overrides, override_keys)` | Apply only whitelisted overrides to the supplied default-config map in place. |
| 43 | `get_config_int(config, key_name, fallback_value)` | Strictly parse an integer; missing or malformed values return the fallback. |
| 44 | `is_maintenance_active(window_config, now_epoch)` | Check an enabled inclusive start/end epoch window. |

### 7. Audit, webhooks and telemetry

| # | Function | Contract |
|---:|---|---|
| 45 | `build_audit_entry(actor_id, tenant_id, action_name, target_kind, target_id, now_epoch)` | Build a structured audit-entry map. |
| 46 | `format_audit_summary(entry)` | Format a compact one-line summary. |
| 47 | `build_webhook_envelope(event_id, event_name, tenant_id, payload, now_epoch)` | Build a versioned `2026-01` webhook envelope. |
| 48 | `filter_webhook_subscriptions(subscriptions, event_name)` | Keep active subscriptions matching the event or `*`. |
| 49 | `compute_sla_bps(total_checks, failed_checks)` | Compute passed-check basis points; no checks means 10000. |
| 50 | `summarize_tenant_health(snapshots)` | Aggregate service/request/error counts and compute error-rate basis points; healthy threshold is at most 100 bps. |

## Runtime and security notes

- This module is domain logic, not a security perimeter. Tenant isolation, permissions, allowlists and quotas must be enforced by the actual service boundary as well.
- `sanitize_text` is a small HTML escaping helper. It is not a complete HTML sanitizer and is not a substitute for context-specific output encoding, a trusted HTML sanitizer, or parameterized SQL.
- The password function is a baseline policy predicate, not a password-strength estimator or password hashing implementation. Store only salted, appropriately expensive password hashes in a separate authentication service.
- Email and phone checks are intentionally lightweight. UUID “shape” checks are not full UUID validation.
- `is_ip_allowed` treats an empty allowlist as allow-all by contract; callers requiring deny-by-default behavior must reject empty policy configuration before calling it.
- `merge_tenant_config` mutates the provided in-memory default map. Pass a per-tenant copy when defaults must remain unchanged.
- Rate-limit buckets, queues, idempotency IDs, audit entries and telemetry are caller-supplied data structures. This module provides deterministic transformations only; it does not provide atomic distributed coordination, durable event storage, cryptographic signatures, webhook delivery or billing settlement.
- Integer-cent calculations avoid binary floating-point money values, but callers remain responsible for domain validation, provider-specific tax rules, rounding policy and overflow limits in downstream systems.

## Verification

`tests/test_saas_common.py` exercises all 50 exports against both the tree-walk interpreter and bytecode VM. Inputs containing records are supplied through JSON fixtures so the tests use the runtime's supported map representation. The module manifest is `stdlib/saas_common.v1.json`.