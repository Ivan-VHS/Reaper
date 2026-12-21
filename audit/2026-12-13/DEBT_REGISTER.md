# Technical debt register — Reaper

Snapshot: 2026-12-13 UTC. This is an evidence-backed working register, not a claim that the entire codebase has been semantically audited.

## P0 — critical

None confirmed by the evidence gathered in this pass. This is not a guarantee that no P0 exists outside the inspected files and CI runs.

## P1 — blocking

- [P1 #840](https://github.com/Ivan-VHS/Reaper/issues/840) — mainline Merge Conveyor shell failure; verify exact failing revision before changing policy.
- [P1 #842](https://github.com/Ivan-VHS/Reaper/issues/842) — enforce default-branch PR/review/required checks.
- [PR #844](https://github.com/Ivan-VHS/Reaper/pull/844) — declare missing `--operators` and `--operators-json` flags; workflows report `action_required`, so not validated.

## P2 — important

- Add private vulnerability disclosure to existing Beelzebul SECURITY.md in the audit PR.
- Map grammar/AST/type/IR/backend/runtime/LSP/Studio source ownership and canonical specs.

## P3 — maintenance / polish

Not classified yet. Defer P3 assignment until file ownership, canonical documents, dependency graphs and active code paths are reviewed; avoid generating cosmetic issues without evidence.

## Evidence boundary

No P0 is confirmed by this evidence pass. P3 polish is not triaged.

Every item needs an owner, acceptance criteria and a test or review artifact before closure.
