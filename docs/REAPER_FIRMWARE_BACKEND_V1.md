# Reaper Firmware Backend v1

**Contract:** \`reaper.firmware/v1\`  
**Domain registry:** \`backend/firmware_domains.rpr\`  
**Native ABI:** \`include/reaper/firmware.h\`  
**Native implementation:** \`src/firmware.c\`  
**Native tests:** \`tests/test_firmware.c\`  
**Status:** bounded adapter-driven full-image transaction implemented; production device adapters, source-level lowering and hardware-in-the-loop qualification remain target-specific work.

## 1. Purpose and language ownership

This backend brings the fifteen firmware responsibilities into Reaper without creating fifteen competing source languages. Reaper remains the single canonical \`.rpr\` language and owns domain contracts, policy, dependency ordering, diagnostics and orchestration. The fifteen entries in \`backend/firmware_domains.rpr\` are typed domain modules:

| Domain | Responsibility | Mechanism owner |
|---|---|---|
| \`firmware.probe\` | Device discovery and identity | Pytyliki |
| \`firmware.silicon\` | Processor and register controls | Pytyliki |
| \`firmware.memmap\` | Flash and device memory layout | Reaper |
| \`firmware.wire\` | UART, USB, SPI, I2C, JTAG transports | Pytyliki |
| \`firmware.boot\` | Boot ROM and bootloader transitions | Pytyliki |
| \`firmware.image\` | Binary image metadata and layout | Reaper |
| \`firmware.patch\` | Deterministic, hash-bound image patches | Reaper |
| \`firmware.flash\` | Authorized update transaction | Trusted platform adapter |
| \`firmware.fuse\` | Irreversible fuse policy | Trusted platform adapter |
| \`firmware.signature\` | Image authenticity and provenance | Trusted verifier |
| \`firmware.package\` | Reproducible firmware packages | Reaper |
| \`firmware.recovery\` | Backup restoration and rollback planning | Reaper + adapter |
| \`firmware.diagnostics\` | Device and firmware diagnostics | Pytyliki |
| \`firmware.bench\` | Hardware-in-the-loop qualification | Pytyliki |
| \`firmware.flow\` | End-to-end update orchestration | Reaper |

Each registry record includes a stable ID, ownership, maturity state, effects, dependencies and evidence. The registry validator checks shape, uniqueness, dependency references and dependency order. A registry entry does not imply that its mechanism or a source-level binding is already implemented.

## 2. Native update path

The first executable vertical slice is a C17 service with a versioned, caller-supplied adapter:

\`\`\`text
Reaper firmware policy / typed plan
        |
        v
reaper_firmware_update(...)
        |
        +--> ABI + target + region + image preflight
        +--> explicit capability admission
        +--> adapter device inspection
        +--> trusted digest/signature verification
        +--> bootloader transition
        +--> caller-owned Flash backup
        +--> erase + bounded chunked write
        +--> read-back comparison
        +--> reset and completion report
        |
        +--> on post-erase failure:
              erase + restore backup + read-back verification
              + reset and rollback evidence
        |
        v
Trusted Pytyliki / OS / vendor adapter
        |
        v
Physical device (only when a qualified adapter is supplied)
\`\`\`

The service itself does not enumerate USB devices, map physical addresses, issue raw I/O instructions, install drivers, open arbitrary native libraries or obtain privileges. All physical operations occur through callbacks supplied by a trusted host adapter.

## 3. C ABI

Include \`reaper/firmware.h\` and provide:

- a target profile containing vendor/product identity, an accepted revision interval and a stable target ID;
- a Flash region containing base, capacity, erase unit, write unit and maximum transfer size;
- a target-qualified image with bytes, load address, version, SHA-256 metadata and signature;
- an adapter implementing identity inspection, cryptographic verification, bootloader entry, Flash read/erase/write and reset;
- explicit capability grants and caller-owned backup/scratch buffers.

The verifier callback must recompute SHA-256 over the image bytes and validate the signature against a trusted key and the declared target. The digest field is metadata, not proof. The backend does not embed a private key or implement trust-store policy.

The update API is bounded and allocation-free. It writes one contiguous image beginning at the declared region base. The image size must fit the region and be aligned to both the erase and write units. The configured chunk size must fit the adapter transfer limit and scratch buffer. This first increment intentionally rejects partial-sector image placement rather than risk erasing adjacent firmware or user data.
Image, backup and scratch memory ranges must be disjoint; overlapping caller buffers are rejected before device inspection.

All ABI structures carry a version and size. Unknown versions, insufficient structures, absent callbacks, missing grants, mismatched target IDs/revisions, invalid memory geometry, insufficient caller buffers and invalid image metadata fail before erase. Device identity and signature checks complete before the bootloader transition.

## 4. Failure and recovery semantics

Before erase, the service reads the complete image-sized backup into caller-owned memory. After erase, any write or read-back failure triggers a restoration attempt:

1. erase the same range;
2. write the original backup in bounded chunks;
3. read it back and compare byte-for-byte;
4. reset the device;
5. report the original failure or the stronger \`rollback-failed\` status.

A failed rollback is never reported as success. A reset failure is reported separately. The service does not claim that rollback is physically possible for every device: the adapter must provide reliable read, erase, write and reset semantics, and the device must support a recoverable boot path.

## 5. Effects, capabilities and safety

The host must grant every required capability explicitly:

- \`firmware.probe\`
- \`firmware.verify_image\`
- \`firmware.bootloader\`
- \`firmware.flash.read\`
- \`firmware.flash.erase\`
- \`firmware.flash.write\`
- \`firmware.reset\`

A missing grant is rejected before any adapter callback is invoked. The source language cannot manufacture capability grants. A production host must additionally bind these grants to a user-approved device session, target identity, adapter identity and auditable operation.

Fuse burning, secure-boot provisioning, bootloader unlocking, debug-lock changes and other irreversible operations are deliberately excluded from the update API. They need device-specific contracts, separate explicit consent, recovery analysis and an independently reviewed adapter.

## 6. Build and verification

The native firmware service is added as the \`reaper_firmware\` CMake leaf and linked into the compatibility aggregate \`reaper_core\`. Its focused C test target is \`native-firmware-backend\`.

\`\`\`sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper_firmware reaper-firmware-tests --parallel
ctest --test-dir build --output-on-failure -R native-firmware-backend
python -m unittest tests.test_firmware_domains
\`\`\`

The native tests exercise success, ABI rejection, capability denial, target mismatch, signature rejection, insufficient buffers, invalid geometry, write failure, read-back mismatch, verified rollback, rollback failure and reset failure using a deterministic fake adapter. These tests prove the service contract against the fixture; they do not qualify a real programmer, board, boot ROM, signature provider or vendor protocol.

## 7. Maturity and next acceptance gates

| Surface | Status |
|---|---|
| Fifteen Reaper firmware domain contracts and dependency validator | Implemented registry |
| Versioned C17 firmware adapter ABI | Implemented |
| Bounded full-image update, read-back and rollback flow | Implemented |
| Deterministic fake-adapter failure and boundary tests | Added; requires repository CI execution |
| Source-level \`.rpr\` lowering into the native firmware ABI | Not implemented |
| Production Pytyliki / OS / vendor adapters | Target-specific; not supplied by this change |
| Real USB / UART / SPI / JTAG discovery and programming | Not claimed |
| Hardware-in-the-loop and power-loss qualification | Not yet evidenced |

The next gate is to implement a real Pytyliki or trusted OS adapter for a specifically named device family, with a versioned DABI64 contract, signed adapter provenance, capability admission, transport tests, power-loss recovery tests and hardware-in-the-loop evidence. Only then may that target be advertised as physically flashable.
