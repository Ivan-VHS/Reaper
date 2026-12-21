# SaaS Common v1 integration

The canonical pure-policy module is `stdlib/saas_common.rpr` and is imported by all eight
Reaper application foundations. Product domain modules expose a narrow, product-specific
adapter; they do not call network, storage, billing providers or operating-system services.

## Capability boundary

This library provides deterministic validation, policy decisions, integer-cent arithmetic,
in-memory queue helpers, pagination, projections, feature-flag evaluation, audit data shapes
and webhook envelopes. It does **not** establish identity, verify a password, resolve a trusted
client IP, persist rate-limit counters, provide distributed idempotency, store sessions,
charge a payment method, sign or deliver a webhook, or collect live telemetry.

Production hosts must supply authenticated caller context, persistent atomic storage,
cryptographic verification, transport, secrets, quotas, observability and explicit capability
grants. A pure Reaper result is a policy decision, not proof that the corresponding host
operation succeeded.

## Corrections applied to the supplied source

- URL slugs reject characters outside lowercase ASCII letters, digits and hyphen.
- UUID-shaped values also validate hexadecimal characters.
- Text sanitization escapes ampersands before inserting HTML entities.
- IP allowlist checks fail closed for an empty or malformed allowlist.
- Queue selection considers pending jobs only and preserves stable tie order.
- `map_alter` calls use Reaper's callback contract (`fn(present, current)`).
- Integer config reads unwrap `try_int` through the ResultValue API.
- Tenant allowlists are enforced as allowlists, not soft preferences.
- Missing/invalid SLA samples return `-1`, and absent telemetry is not marked healthy.
- Maintenance windows use an exclusive end boundary.

## Verification

`tests/saas_common_v1.rpr` exercises the common module, including negative/security
cases. `tests/saas_application_integration.rpr` executes bridge functions from each
application domain. CI runs both through the Reaper reference runtime.
