# Banka domain framework family
> **Framework ownership:** the fifteen Banka records are domain-specific implementation subprofiles, not fifteen additional public framework families. The final public registry remains Kapsul, ESTROMO, PZERO, Odin-Odin, HWGX and Zozo. Their owner IDs are assigned by `framework_registry_legacy_ownership()` in `frameworks/catalog.rpr`.


See [the specification](../../docs/BANKA_DOMAIN_FRAMEWORKS_V1.md), [manifest](manifest.v1.json) and [conformance fixture](../../examples/banka_frameworks_smoke.rpr).

Executable source is Reaper `.rpr`. External dialect parsers, native AOT support and host/device dispatch are not implemented; modules validate records and create review-only plans.
