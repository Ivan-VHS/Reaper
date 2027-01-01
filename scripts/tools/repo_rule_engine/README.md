# Reaper Repository Rule Engine

This developer tool is a Reaper-native planner for deterministic repository policy and maintenance rules.

## Source

- **domain.rpr** — conditions, templates, rule ordering, virtual workspace and plan builder.
- **main.rpr** — JSON snapshot entry point.
- **checks.rpr** — regression scenarios for the reference tree-walk runtime and VM.

The module has no ambient filesystem, Git or HTTP authority. It transforms a bounded JSON snapshot into a deterministic change plan and explicit host request envelopes.

## Execute

From the repository root:

```sh
python -m reaper --check tools/repo_rule_engine/domain.rpr
python -m reaper --check tools/repo_rule_engine/main.rpr
python -m reaper --check tools/repo_rule_engine/checks.rpr
python -m reaper tools/repo_rule_engine/checks.rpr
python -m reaper --engine vm tools/repo_rule_engine/checks.rpr
```

## Native host request preflight

include/reaper/repo_rule_host_contract.h exposes a typed C17 validator for the GitHub PR request envelope. It is deliberately a pure validation boundary: it does not perform Git, filesystem, network or credential operations. See docs/REAPER_REPO_RULE_ENGINE_V1.md.

## Current limitations

The current Reaper reference runtime is Python-backed. Reaper code is the canonical rule/planning implementation, but this is not yet a native-C Reaper implementation. The current Reaper source surface does not provide the Python regex engine or a built-in GitHub HTTP transport. replace is literal text replacement. Local atomic-write and GitHub REST adapters remain separate implementation work and must consume the explicit host envelopes.
