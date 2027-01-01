# Human Agency Runtime v1

The Reaper reference runtime now has a host-independent implementation of the shared user-agency contract in `reaper/agency.py`.

## Implemented contracts

- Append-only revision history with restore-to-any-retained-revision.
- What-if previews, compare-and-swap commit and stale-preview rejection.
- Versioned open JSON export/import with SHA-256 integrity check.
- Typed action registry with input/output contracts and capability gates.
- Irreversible operations are proposals; execution requires explicit human confirmation.
- Deterministic shared register merge, author-attributed comments and source-ranked explanations.
- Adaptive UI profile derivation for vehicle, noise, visual fatigue and one-hand operation.
- Privacy receipts, subject erasure, scoped/expiring memory and daily notification budgets.
- Extension manifest validation with capability and step limits.

## Verify

```sh
python -m unittest tests.test_human_agency -v
python -m reaper --check policy/human_agency_policy_v1.rpr
```

## Host boundary

The module is deterministic and has no implicit filesystem, network, clock, UI or shell access. A host must provide persistence, timestamps, UI rendering and action handlers. Export integrity is not a digital signature or encryption. Extension validation is a policy gate, not an OS process sandbox. Reaper remains the canonical readable policy layer; other repositories implement their own domain-specific native surfaces.
