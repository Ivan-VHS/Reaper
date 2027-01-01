# Reaper Provider Federation v1

This plan records the intended all-to-all provider graph for the 12 peer repositories. Reaper is the central host and an explicit consumer. Each provider is exposed to the other 11 peer repositories plus Reaper; a provider never consumes its own exports.

## Current implementation boundary

- Reaper owns the native module loader, SHA-256 artifact pin, typed registry, saturation registry, provider SDK entrypoint, registration fan-out, sealing and consumer client ABI.
- Eleven peers use native C ABI adapters over their own canonical C/C++ implementations.
- Builder-UPT uses its native Reaper module transport; it is not a DLL.
- Every peer embeds the SDK headers, provider client ABI, runtime contract and machine-readable system contracts. The runtime implementation stays single-source in Reaper to avoid version drift and duplicate registry state.
- Each peer has a draft PR with adapter, build/test target, and the common provider_open / provider_call / provider_close interface.

## Activation gate

The JSON file is a federation plan, not a loadable runtime manifest. Artifact paths and digests are deliberately null because peer CI builds have not produced verified artifacts. Before binding, the release process must publish the platform-specific native library, pin its SHA-256, source revision and manifest digest, promote maturity to verified, load all entries, import the Builder-UPT module, and seal the registry.

The central runtime fixture registers one actual test shared library for all 12 peer consumers and proves that each receives a separate binding and invokes the same implementation. This verifies host fan-out and the common client ABI. It does not substitute for the real peer-to-peer provider calls; those remain blocked on successful provider CI and artifact publication.

Native modules execute in-process. SHA-256 detects artifact-byte mismatch; it is not a sandbox, publisher signature or privilege boundary.