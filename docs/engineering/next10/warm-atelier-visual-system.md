# Warm Atelier visual rollout — Ivan-VHS/Reaper

**Task:** Apply the photo-derived Warm Atelier visual language to the existing interface without changing product behavior or introducing an unapproved language/runtime.

## Known / Inferred / Unknown

- **Known:** undefined
- **Inferred:** undefined
- **Unknown:** undefined

## Rolling NEXT-10

1. **Visual contract and source alignment** — Define the canonical palette, shared components and product-specific invariants from the supplied reference.  
   Gate: Reviewable Warm Atelier visual specification with explicit light/dark and semantic states.  
   Risk / fallback: Keep project-owned color semantics intact.  
   Confidence: High; Status: Verified

2. **Mora theme data** — Update the repository's Mora theme source to version 3 warm-neutral roles.  
   Gate: JSON parses; all required semantic roles exist.  
   Risk / fallback: Unknown external consumer schema; retain current field shape.  
   Confidence: High; Status: Verified

3. **Reaper Studio contract** — Align the editor/workbench visual contract with the warm palette.  
   Gate: Token table and status semantics match the shared contract.  
   Risk / fallback: Do not claim native UI changed without toolkit adapter evidence.  
   Confidence: High; Status: In progress

4. **Theme adapter inventory** — Locate the actual native Studio theme source and all consumers.  
   Gate: Documented source-to-adapter map.  
   Risk / fallback: Current inspected shell contract is policy, not a renderer.  
   Confidence: Medium; Status: Ready

5. **Native adapter integration** — Implement only through the repository-approved language and current toolkit.  
   Gate: Real application theme persists across restart.  
   Risk / fallback: Python/bootstrap surfaces remain outside the selected implementation boundary.  
   Confidence: Low; Status: Blocked

6. **Contrast and focus regression** — Add/extend native checks for light/dark role pairs and keyboard focus.  
   Gate: 4.5:1 normal text; focus visible in both themes.  
   Risk / fallback: Toolkit rendering can differ from token math.  
   Confidence: High; Status: Ready

7. **Workbench layout review** — Review editor, diagnostics, debugger and inspector at desktop and compact widths.  
   Gate: No hidden labels or lost actions; editor remains primary.  
   Risk / fallback: Real screenshots require a runnable host build.  
   Confidence: Medium; Status: Ready

8. **State and capability regression** — Exercise denied actions, failed jobs, stale results and unavailable services.  
   Gate: Existing shell command/capability tests pass unchanged.  
   Risk / fallback: Theme changes must not mask unavailable states.  
   Confidence: High; Status: Ready

9. **Documentation and migration notes** — Document native adoption status and fallback behavior.  
   Gate: Docs distinguish config, spec and verified runtime behavior.  
   Risk / fallback: Avoid asserting UI integration from JSON alone.  
   Confidence: High; Status: Ready

10. **Final review and delivery** — Review diff, run repository checks and open a narrow PR.  
   Gate: PR contains evidence and a truthful verification report.  
   Risk / fallback: Windows-native verification may need a Windows runner.  
   Confidence: High; Status: Ready

## Current execution note

Changes are isolated on `feat/warm-atelier-visual-system`. A written theme or stylesheet update is not proof of a native application screenshot. Report build, browser, Windows-host and visual-regression checks only after they are actually run.
