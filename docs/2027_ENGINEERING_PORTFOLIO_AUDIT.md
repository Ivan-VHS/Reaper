# 2027 Engineering Portfolio Audit — baseline snapshot

**Snapshot:** 2026-12-28  
**Account:** Ivan-VHS  
**Repositories inspected:** 11 repositories visible to the connected GitHub account.  
**Scope:** recursive default-branch tree inventory, selected repository instructions and CI workflows, and active GitHub Rulesets. This is a bounded API-visible snapshot, not a full source-code security review.

## Inventory

| Repository | Tree entries* | Workflow files | Main engineering emphasis |
|---|---:|---:|---|
| Pytyliki | 2,052 | 117 | C11 native systems, ABI, low-level mechanisms |
| Reaper | 5,695 | 157 | Reaper language, compiler, runtime, tooling |
| OPlague | 1,467 | 111 | OPL/OPLAG, device and driver evidence, guarded transactions |
| VentuSample | 1,639 | 102 | Offline audio/DSP, C++20 parity and rendering |
| DAK | 6,638 | 187 | Duck OS, kernel, boot, memory and device integration |
| Kaskad | 1,221 | 87 | Mathematics-first research and exact computation |
| SAM | 742 | 49 | Merge control plane, eligibility and idempotent actuation |
| Kungen | 732 | 40 | Karate curriculum, sourced content and supporting tooling |
| Potreby | 658 | 13 | C++20/X11 fighting game, deterministic simulation and assets |
| DIND | 250 | 5 | Manifest-driven animation/video pipeline |
| Noi | 4 | 1 | Minimal repository scaffold; product/release scope not yet documented |

*Tree entries include directories and files returned by GitHub's recursive tree endpoint. Workflow counts are YAML workflow definitions under `.github/workflows`; they do not prove that each workflow is enabled, useful, unique or recently successful.

The scan returned **21,098 tree entries** and **869 workflow definition files** across the portfolio. The right response is not to maximize or blindly delete workflow files. Map each workflow's triggers, jobs, permissions, required status contexts, artifacts and unique coverage; consolidate only after proving that no distinct contract is lost.

## Active Rulesets observed

The API-visible active rulesets on 2026-12-28 show:

| Repositories | Active ruleset observation |
|---|---|
| Pytyliki, Reaper, OPlague, VentuSample, DAK, Kaskad, SAM, Kungen, DIND | The inspected active ruleset contains only the branch-deletion prohibition. It does not itself require PRs, status checks, or block non-fast-forward updates. |
| Potreby | PR rule exists, but required approvals = 0 and required status checks = 0; non-fast-forward updates are blocked. |
| Noi | PR rule exists, but required approvals = 0 and required status checks = 0; non-fast-forward updates are blocked. A code-quality rule is also present. |

This table describes the active rulesets returned by the GitHub Rulesets API. Classic branch-protection endpoints returned HTTP 403 to the connected integration, so any separate branch-protection rules could not be verified. Do not infer their absence from this snapshot.

## Portfolio-wide remediation order

1. **Protect main:** configure PR-based changes, no force-push, required checks that actually exist, and a review policy compatible with the maintainer model. Do not select a status context until it has run successfully and its job name is unique.
2. **Make checks enforceable:** identify one fast required CI lane per repository. Add deeper native sanitizers, fuzzers, platform matrices and security scans to scheduled/release lanes where appropriate.
3. **Audit workflow sprawl:** the largest repositories have 87–187 workflow definitions. Find duplicate triggers and duplicate validation before merging or retiring workflows. Preserve special release, cross-repository and platform gates.
4. **Harden supply chain:** inspect every third-party action reference, workflow token permission, dependency lockfile, release artifact and secret-scanning configuration. Prefer GitHub workflow dependency lockfiles; otherwise use verified full-length action SHAs.
5. **Measure evidence:** map each engineering-standard rule to a real command, check run, release artifact or reviewed record. Avoid claims based on file existence.
6. **Qualify the minimal scaffold:** Noi needs a declared product purpose, supported runtime, build/test path and release status before feature maturity can be assessed.

## Repository-specific first gates

- **Pytyliki:** make C11 ABI, memory-safety and sanitizer checks run on relevant PR changes, not only on scheduled/manual runs; retain a separately qualified hardware path.
- **Reaper:** gate grammar, semantic analysis, compiler, reference engine and VM/native parity with conformance fixtures; preserve the exact public language and ABI contracts.
- **OPlague:** separate read-only device/package evidence from authorized device transactions; test authorization, expiry, post-state verification and audit receipts.
- **VentuSample:** preserve offline rendering; use numerical/audio golden fixtures and parity gates before changing DSP implementations or language ownership.
- **DAK:** qualify boot, memory, process, scheduler, syscall, VFS and device paths against explicit emulator/hardware profiles; separate host tools from freestanding kernel code.
- **Kaskad:** preserve research provenance and exact arithmetic; computational verification must never be promoted to mathematical proof.
- **SAM:** maintain one normative merge policy and one GitHub auto-merge actuator; keep stale or ambiguous checks/reviews fail-closed and every side effect idempotent.
- **Kungen:** keep karate scope, historical provenance, source citations, image/video licenses and training-safety boundaries intact.
- **Potreby:** retain Debug/Release builds, deterministic 60 Hz simulation, data/asset validators and package verification against the exact source revision.
- **DIND:** keep path resolution under the project root, validate manifests before external rendering, pin runtime inputs and distinguish a submitted render from an inspected output.
- **Noi:** do not claim maturity from the auto-merge workflow; first declare scope and add a meaningful, required validation check before allowing labeled auto-merge to carry risk.

## Limitations

This pass did not execute repository builds, tests, sanitizers, fuzzers, security scans or real hardware/rendering tests. It did not inspect every workflow file, every dependency manifest or every branch. It therefore establishes an inventory and a prioritized gap list, not a passing security/compliance score.
