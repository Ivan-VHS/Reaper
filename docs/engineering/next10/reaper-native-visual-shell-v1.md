# Next-10 forecast — Reaper Native Visual Shell v1

**Forecast date:** 2026-12-11  
**Branch:** feat/reaper-native-visual-shell-v1  
**Confidence:** medium  
**Current maturity:** native math + declarative source contracts; renderer integration not yet implemented.

## Known / inferred / unknown

**Known:** Reaper already owns a 22-token IVHS canonical palette, a C17 UI geometry leaf, an existing Studio semantic shell, and a Tk / Win32 host profile. The repository policy requires a meaningful C17 anchor and Reaper source for general workflow contracts. The submitted visual brief requests OKLCH derivation, contrast gates, CVD checks, glass/button descriptors, deterministic spring motion and frame budgets.

**Inferred:** a versioned native visual-shell leaf is the lowest-risk way to add numerical behavior without duplicating palette ownership or rewriting the existing theme host.

**Unknown:** the precise GPU/window-compositor capability surface, host-side pointer/haptic support, and the level of APCA conformance expected by downstream consumers. No renderer capability is assumed until the host supplies an explicit adapter contract.

## Ten project-specific stages

| # | Stage | Dependency | Gate / evidence | Status |
|---|---|---|---|---|
| 1 | Inspect palette, language grammar, geometry leaf and host profile | None | Existing contracts identified; no second palette or CSS path added | Complete |
| 2 | Define visual-shell ownership and data-flow boundary | 1 | Reaper owns semantics; C17 owns bounded math; host owns rasterization | Complete |
| 3 | Add Reaper palette, contrast, CVD, material, motion, typography and layout contracts | 2 | Versioned source and conformance test committed to feature branch | Implemented; parser execution pending |
| 4 | Add C17 OKLCH/APCA-adapter/CVD/material/spring/frame library | 2 | Standalone C17 compile with strict warnings and numerical regression suite | Implemented; repository CI pending |
| 5 | Wire native leaf, install header and CTest target | 4 | CMake target graph resolves on supported toolchains | Implemented; CI pending |
| 6 | Run Reaper parser/conformance and native CTest in CI | 3, 5 | Both language and native test suites pass; no warning regressions | Pending |
| 7 | Add a host adapter for native focus, DPI, reduced motion and opaque fallback | 3, 6 | Tk / Win32 host preserves keyboard and high-contrast behavior | Pending |
| 8 | Add optional GPU material adapter with frame-time LOD | 7 | Explicit capability probe, bounded resource budget, opaque fallback | Deferred |
| 9 | Replace local APCA measurement adapter with official apca-w3 integration or validated equivalent | 6 | Licensing review, current-version parity vectors and polarity checks | Pending |
| 10 | Visual regression, CVD usability review and release contract | 7, 8, 9 | Snapshot evidence, accessibility review, versioned release notes | Pending |

## Risks and mitigations

- **APCA implementation drift:** the included C17 helper is a local measurement adapter, not an official conformance implementation. The production gate must use or cross-check the current official apca-w3 package.
- **Palette divergence:** token values remain owned by the existing Triad 22 JSON file; this feature contains no duplicate palette values.
- **Renderer overclaim:** glass descriptors do not execute shaders. The default path is an opaque native fallback until the host confirms a volumetric adapter.
- **Accessibility regression:** color must never be the sole state signal; reduced motion, focus indication, keyboard traversal, DPI and text scaling remain host requirements.
- **Frame instability:** spring stepping is bounded to 1/60 second and the host receives explicit 60 / 120 Hz budgets with LOD fallback.

## Immediate next action

Run the branch's CI, repair any Reaper grammar or C/CMake findings, then implement the smallest Tk / Win32 host adapter that consumes the descriptors while preserving the existing theme and geometry APIs.
