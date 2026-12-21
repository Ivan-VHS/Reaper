# Reaper Infernal Foundations v1

Status: executable Reaper policy slices plus a C17 content-address/attestation facade.

## Phantom Mesh

The Reaper contract chooses verified local-fresh data, permitted local-stale data, a remote source, a declared local analogue, or explicit unavailability. It never synthesizes successful content. Prefetch admission is bounded by byte budget, priority and the presence of connectivity. Transport and durable operation journals remain DAK RMSP providers.

## Crypto Fabric

The C17 Repo Fabric API computes domain-separated REAPER-CAS-V1 identifiers by using the existing Reaper SHA-256 implementation. Attestation checks byte identity and then delegates signature authenticity to a caller-supplied provider. The SHA-256 digest is not a signature. No private key store, signing implementation, encrypted vault or zero-knowledge proof is claimed.

## Splinter

Policy gates high/critical unresolved module debt and global critical deploy debt. Resolution requires test success, regression coverage and contract update. Production fault injection and automatic disruption are not part of this policy.

## Power Governor

The language policy emits advisory states from normalized telemetry. Missing telemetry remains unknown; critical temperature has precedence. The contract does not probe hardware or change CPU frequency, voltage, body-bias, clocks, process affinity or task priority.
