# DAK Anthem — Reaper Build Orchestration Contract v1

**Owner:** Reaper owns build-plan semantics, target selection policy, validation order and reviewed orchestration. DAK owns kernel, OS-image and platform implementation. Builder-UPT owns local toolchain discovery and guarded build execution.

A Reaper plan describes a reproducible build; it is not a device-flashing instruction. Every plan names an immutable source revision, CPU architecture, mobile device class, exact device-profile reference (or an explicit unqualified planning state), build steps, expected artifacts and verification suites.

Supported target classes are smartphone, tablet, foldable, rugged handheld, mobile PC and other explicitly profiled mobile devices. CPU architecture and device class are independent axes.

## Admission rules

1. Never infer a supported phone from an SoC family, Android compatibility or a product family name.
2. A compile-only plan may exist before a physical device is qualified; it must remain plan-only and must not produce an installable/support claim.
3. A device image plan must bind one exact profile ID and that profile must be supported in DAK's authoritative registry.
4. Build steps use executable plus argument arrays. Shell interpolation, implicit environment inheritance and unbounded timeouts are prohibited.
5. Package output carries hashes, source revision, toolchain identity, test receipts and device-profile identity.
6. No Reaper workflow unlocks bootloaders, writes partitions, flashes firmware or changes radio/modem state.

Missing profile, unknown architecture, class mismatch, stale source SHA, unpinned toolchain, missing test receipt and ambiguous artifact path are hard errors. A successful plan validation is not proof of a bootable Anthem release.
