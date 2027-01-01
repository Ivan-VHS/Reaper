# Application Suite Consolidation — Reaper command deck

This is the Reaper-owned governance and verification tool for the DAK application suite registry.

## Validate and execute

```sh
python -m reaper --check applications/suite_consolidation/domain.rpr
python -m reaper --check applications/suite_consolidation/main.rpr
python -m reaper --check applications/suite_consolidation/checks.rpr
python -m reaper applications/suite_consolidation/checks.rpr
python -m reaper applications/suite_consolidation/main.rpr
```

The suite registry is versioned in `suites.v1.json`. DAK consumes generated projections for the desktop Mora launcher and DAK ANTHEM mobile catalogue. The source domain implementations stay in their owner repositories.

Legacy identifiers are compatibility routes into one suite module. They must never create a second source implementation.
