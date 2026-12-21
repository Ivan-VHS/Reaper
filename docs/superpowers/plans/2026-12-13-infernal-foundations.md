# Infernal Foundations v1 — Implementation Plan

## Scope and constraints

Deliver the first real, bounded slice across Reaper and DAK. Keep Reaper as policy/compiler owner and DAK as OS/native owner. Work on branch feat/phantom-crypto-splinter-power; merge remains subject to review and required checks.

## Tasks

1. Add Reaper executable policy contracts and a smoke test for offline-source selection, attestation admission, debt gates and advisory power policy.
2. Add Reaper C17 Repo Fabric API backed by the existing SHA-256 code; add digest, domain separation and verifier-callback tests.
3. Add DAK C11 LWW/PN-counter merge, CAS digest/provider boundary, debt ledger and power-governor primitives.
4. Add DAK Reaper policy mirrors and regression coverage where the existing DAK policy test runner supports them.
5. Wire CMake and repository workflows; run focused CTest, Python/Reaper smoke and full repository suites.
6. Document implemented, provider-dependent and hardware-blocked boundaries; inspect the complete branch and open PRs.

## Verification gates

- Reaper: python -m unittest tests.test_infernal_foundations; CMake native build and CTest for SHA-256/Repo Fabric.
- DAK: CMake configure/build/CTest, including the new dak-infernal-foundations tests; full existing Python suite and native CI.
- Final: branch diff contains only task-owned paths; no main-branch writes; two reviewable PRs, no automatic merge.

## Failure policy

A missing network, key-store, persistence, signature, or physical hardware provider is an explicit unavailable result. Do not fill those gaps with mock production behavior or claim parity.
