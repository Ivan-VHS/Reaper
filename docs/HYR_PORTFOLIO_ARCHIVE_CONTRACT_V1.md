# HopeYouRise portfolio archive contract v1

**Owner:** Reaper portfolio coordination  
**Consumer:** Ivan-VHS/HopeYouRise  
**Task ID:** 2027-01-01-hyr-zig-native-profile

## Authority

Reaper's \`portfolio-work-order.json\` is the canonical list of the 13 repository contributions for this task. Each row names its actual repository, contribution, deliverables and implementation status. The HopeYouRise bundle must not maintain a parallel, incomplete list of selected artifacts.

## Bundle contract

The archive contains:
- the complete HopeYouRise root project, including its C17 runtime, Zig conformance code, Avalonia editor shell, tests, documentation, integrations, provenance and project-native build files;
- every deliverable path named by each of the 12 companion repository rows in the canonical work order;
- each companion repository's \`.portfolio/task.json\`, README/architecture context where present, and available root license/notice files;
- the canonical Reaper work order, source commit receipt, chat development catalog and SHA-256 file inventory.

Companion repositories remain independent source authorities. The portable HopeYouRise bundle carries their task-specific contribution artifacts and provenance, not a disguised copy of every unrelated project file. The receipt points to the exact companion commit and upstream repository. Full source repositories remain available at their original GitHub URLs.

## Required checks

1. All 13 repository identifiers appear exactly once in \`required_repositories\` and in the work-order rows.
2. All rows use the same task ID, have a substantive contribution, at least one deliverable and a valid \`implemented\` or \`verified\` state.
3. Each companion repository task record matches the canonical task ID, repository identifier and deliverable list.
4. The bundle input manifest contains every companion deliverable exactly once and no undeclared path.
5. Every deliverable exists at its pinned source commit; every selected source commit is recorded.
6. Git object format is derived from the pinned commit length so SHA-1 and SHA-256 repositories can both be fetched correctly.
7. The archive contains no unresolved Git LFS pointers and no Python source/runtime/package artifacts in the Python-free engine bundle.
8. ZIP integrity and the external SHA-256 sidecar are verified before upload.

Any failed check blocks packaging. A workflow artifact is not a release until the exact archive commit, source receipt, native test results and portfolio gate are recorded.

## Ownership boundaries

- HopeYouRise owns reusable C17 engine mechanisms, the versioned editor ABI and the bounded desktop integration shell.
- Reaper owns language-side policy, gameplay contracts and the global contribution matrix.
- Duck owns operating-system and user-space host providers.
- Potreby and other consuming games own game-domain rules, roster, content and balance.
- VentuSample owns creative audio, DSP and audio rendering; the engine bundle does not add an audio runtime.
- The ZIP preserves upstream license and notice files; it does not relicense companion code under the HopeYouRise root license.

## Rebuild entry point

The single canonical packager is \`scripts/build_portfolio_bundle.sh\` in HopeYouRise. It reads the pinned all-deliverable manifest, validates it against the Reaper work order and uploads \`HopeYouRise-portfolio-<source-sha>.zip\` with its SHA-256 sidecar through the HopeYouRise portfolio workflow.
