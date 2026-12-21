# AETHER-2X power policy ABI

**Shared telemetry ABI:** 0x00040200  
**Implementation:** native C17 policy library  
**Status:** policy and adapter contract only; no built-in privileged platform driver

## Implemented

- Versioned telemetry structure with the field layout shared with Pytyliki's C11 AETHER snapshot.
- Strict validation of ABI version, structure size, known flags, metric validity, percentage ranges and residency basis points.
- Deterministic profile selection for Balanced, Eco-2X, Ultra-Survival, Performance and Quiet, based on caller-supplied interaction, audio/network, thermal and idle-prediction context.
- An adapter boundary that may apply a power hint to the current application only. The callback must be explicitly supplied and granted REAPER_AETHER_CAP_CURRENT_PROCESS_HINT; requests targeting another PID are denied.
- Native C17 conformance tests for malformed telemetry, user activity/audio bypass, thermal policy and capability denial.

## Ownership boundary

Reaper owns policy contracts, validation and the shared ABI. It does not own the operating-system scheduler, hardware drivers, a Type-1 hypervisor or firmware update path. A platform callback is an interface, not proof that a privileged driver exists.

This module does not write MSR/PMIC registers, adjust voltage/frequency, coalesce APIC/GIC interrupts, freeze other processes, map physical memory, configure PCIe/NVMe/Wi-Fi/display power states, or execute NPU inference. It does not certify the energy-saving percentages or the claimed 2x battery-life improvement from the AETHER-2X design document.

## Build and verify

~~~sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-aether-power-tests
ctest --test-dir build -R native-aether-power-policy --output-on-failure
~~~

## Integration direction

Pytyliki is the native host-observation owner: it collects power-source and battery information and supplies provenance-bearing telemetry. Reaper consumes the same versioned contract to validate policy and issue an explicitly authorized current-application hint. A future privileged actuator must be a separately reviewed OS adapter with a signed installation path, rollback, watchdog and platform-specific tests.
