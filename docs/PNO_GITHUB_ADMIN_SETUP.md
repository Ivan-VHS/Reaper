# PNO — GitHub enforcement setup

**Purpose:** turn the PNO workflow into an enforced repository rule. A workflow existing in a branch is not enough: GitHub must require its check before merging.

## Audit snapshot

On 2026-11-29, the connected GitHub Rulesets endpoint returned the following active ruleset records with an empty `rules` array and three bypass entries configured with `always`:

| Repository | Ruleset ID | Observed state |
|---|---:|---|
| Pytyliki | `28254466` | empty rules; broad always-bypass entries |
| Reaper | `28254493` | empty rules; broad always-bypass entries |
| OPlague | `28254366` | empty rules; broad always-bypass entries |
| DAK | `28254430` | empty rules; broad always-bypass entries |
| VentuSample | `28254451` | empty rules; broad always-bypass entries |
| Kaskad | `28268207` | empty rules; broad always-bypass entries |

This describes the visible Rulesets response only. The connected integration could not read the legacy branch-protection endpoint (HTTP 403), so this audit does not claim that no other protection mechanism exists.

## Required administrator actions

In GitHub, open **Repository → Settings → Rules → Rulesets** and edit the ruleset targeting `main`. Apply these settings:

1. **Enforcement status:** Active. Target branch: `main`.
2. **Require a pull request before merging.** Set minimum approvals to 1. PNO itself requires 2 for high-assurance paths.
3. **Require status checks to pass:** add the exact check name `PNO / independent-review` and retain the repository's existing mandatory CI, security and completeness checks.
4. **Dismiss stale pull request approvals** when new commits are pushed. Require conversation resolution.
5. **Block force pushes and branch deletion** for `main`.
6. **Bypass list:** remove broad `always` entries. Keep only a narrowly scoped emergency bypass, preferably requiring a pull request or an auditable incident record. A bypass is not an approval.
7. Do not allow routine administrators, bots or automation to mark their own work approved. Review count alone does not replace the PNO check.

After saving, inspect the ruleset again and verify that `PNO / independent-review` appears among required checks. Open a harmless test PR and confirm that merging is blocked while PNO is pending/failing and permitted only after the required independent attestations and CI pass.

## Rollout/bootstrap exception

The first PNO rollout PR cannot be evaluated by a checker that does not yet exist on `main`. The trusted gate deliberately refuses self-approval; candidate code is only syntax-tested and unit-tested without approval credentials. The rollout PR therefore requires a real, separately performed independent human review and must not be merged by the new auto-merge workflow.

After the rollout is merged, every subsequent PR is evaluated using the checker and policy loaded from the base branch. A change to the checker, policy or schema is itself high-assurance.

## Verification record

Record the following after applying settings:

- repository and ruleset ID;
- date and administrator;
- exact list of required status checks;
- bypass actors and justifications;
- test PR URL and observed blocked/allowed outcomes;
- any remaining exceptions.

Until this verification record exists, classify enforcement as `PARTIALLY_ENFORCED`, not fully enforced.
