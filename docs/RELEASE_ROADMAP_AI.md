# Reaper — IDE end-to-end release roadmap

Apply the shared intent → implementation → integration → verification → release cycle within Reaper's current architecture and Reaper/Pytyliki language policy.

## Delivery sequence

1. **Baseline audit:** inventory app entrypoints, editor/document model, project/workspace handling, language services, build/run/debug flows, UI design system, tests, packaging and known defects.
2. **Reliable project workflow:** verify create/open/save/close, recovery, settings, file navigation and project configuration; cover corrupted files, permissions, large files and unsaved changes.
3. **Editing experience:** complete the actual editor path—navigation, search/replace, diagnostics display, syntax services, accessibility, keyboard operations and high-DPI behavior—based on current implementation, not a wholesale editor rewrite.
4. **Language/toolchain integration:** connect Pytyliki and Cascade through stable interfaces; validate diagnostics, build/run, symbol navigation and version mismatch behavior.
5. **Developer tools:** complete supported terminal, debugger, breakpoints, variable inspection, logs and profiling workflows. Mark unsupported features explicitly rather than showing inert UI.
6. **Oplag integration:** install, enable, disable, update and recover extensions with permission/error handling and compatibility checks.
7. **UX and reliability:** audit every primary user journey, fix evidenced friction, test state persistence and failure recovery; keep design decisions and screenshots in repository documentation where appropriate.
8. **Release pipeline:** test matrix, clean installation/upgrade/uninstall, signed artifacts where available, changelog, user guide, RC feedback and final release gate.

## Definition of done

A user can install Reaper, open a real project, edit and run supported code, diagnose errors, and recover from ordinary failures. Each claimed workflow has tests or recorded manual verification.