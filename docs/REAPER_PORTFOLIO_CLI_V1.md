# Reaper CLI portfolio commands

The canonical entrypoint is `reaper portfolio`. It is the one discovery and routing surface for all 13 connected repositories.

- `reaper portfolio list` — list repository identities, responsibilities and capability operations.
- `reaper portfolio show <repository>` — inspect one peer by short ID or exact `Ivan-VHS/name`.
- `reaper portfolio plan --repository <id> --operation <name> [--grant <effect> ...]` — resolve the exact capability owner, validate effects and return a non-executing plan.
- `reaper portfolio verify` — validate the embedded portfolio registry.

Planning does not run peer code. A peer's state must be upgraded from `contract-only` only after a real provider is bound, the owning repository tests run, and the peer can return a revision-bound receipt accepted by Reaper.

The source entrypoint is `reaper/portfolio_cli.rpr`; the package dispatcher is `reaper/__main__.rpr`; the underlying routing authority is `reaper/portfolio_gateway.rpr`.
