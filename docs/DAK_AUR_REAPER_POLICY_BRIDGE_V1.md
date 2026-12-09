# Duck AUR ↔ Reaper Update Policy Bridge v1

## Ownership

- Duck owns the OS updater, package transport, installation, slot I/O, boot
  control, durable transaction records, recovery and release enforcement.
- Reaper owns deterministic package/update policy source and semantic
  contracts. Reaper policy is not privileged and cannot directly write disks,
  edit boot variables or claim cryptographic verification.
- The C11 module in the DAK repository at `aur/` is the native execution core. Its callbacks
  must be implemented by Duck trust, WAL, storage and boot services.

## Shared policy fields

Reaper `update_policy.rpr` and DAK `dak_aur_manifest` represent the same
conceptual release fields: package identity, semantic version, architecture,
monotonic release sequence, payload size, SHA-256, security epoch, signer,
signature verdict and exact base version.

The Reaper signature verdict is a policy input/evidence label. The Duck trust
adapter must independently verify the canonical signed bytes; callers cannot
set a boolean to bypass cryptographic verification.

## Transaction ordering

The native engine requires the following order:

`validate → verify trust → admit → write inactive slot → verify slot →
persist PREPARED → persist BOOT_PENDING → arm boot slot`.

The BOOT_PENDING record is the write-ahead intent. The WAL adapter must provide
durable completion semantics. The boot-control adapter must publish slot
selection atomically and support restoring the previous slot.

## Completion boundary

The C core and Reaper policy contract form an implemented update-policy slice.
A complete production updater additionally requires Duck-owned implementations
for cryptographic trust, repository metadata freshness, DUP payload handling,
durable WAL storage, real slot I/O, boot-control integration and post-boot
health evidence. Do not mark AUR stable or enable unattended system updates
until these integration gates and fault-injection/QEMU recovery tests pass.
