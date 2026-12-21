# README and Visual Documentation Standard

**Scope:** Reaper README family, documentation indexes, diagrams and visual assets. Source code, tests, schemas and CI remain authoritative for product behavior.

## Publishing principles

- Lead with a factual one-line statement of the language, audience and primary workflow.
- Keep the repository-specific hero, CI/license badges, navigation and the quick start near the top.
- Prefer a single deliberate visual direction over plain light-background template mockups.
- Distinguish the Python compatibility reference runtime from the partial native C17 track everywhere.
- Label authored diagrams and planned UI concepts accurately.
- A documentation refresh is not a software release and must not invent a language version or a passing CI state.

## README sequence

Product hero → one-line pitch → badges/navigation → maturity boundary → requirements and quick start → documentation-revival comparison → implementation matrix → repository-specific technical atlas → Mermaid architecture → real configuration/trust boundaries → repository map → verification and roadmap links → contribution/license.

## Hero assets

Use the single dark Reaper hero asset at `assets/readme/hero-banner-dark.svg` with accessible alt text. Do not add a plain light-background duplicate or a theme-switching picture pair. SVG assets must be self-contained and use no external network resources.

## Screenshots and architecture visuals

- Do not republish the retired legacy Studio capture with its default host title/menu strip.
- Capture a replacement only after the Studio interface has a finished, repository-specific visual design and the capture has been reviewed.
- Prefer repository-specific, technically informative diagrams in `docs/visual-atlas/`; avoid generic white-background cards and top navigation strips presented as product UI.
- Do not call architecture diagrams screenshots.
- Add meaningful alt text and captions. Never depict a planned native compiler or IDE surface as implemented.
- If no verified capture exists, say so and use clearly labelled schematics.

## Technical accuracy

- Commands must match `pyproject.toml`, test discovery and CMake targets.
- Do not say native C17 has full parser/runtime/compiler parity.
- Describe LSP/DAP as local stdio services with their documented limitations.
- Document FFI and Node.js trust boundaries; do not invent an HTTP service, account, `.env` file or API credentials.
- Keep roadmap items in roadmap documents, not in the implemented feature table.

## Localization and acceptance

Keep English, Ukrainian, Russian and Simplified Chinese READMEs aligned in commands, status and architecture. Preserve exact CLI names and filenames. Before merge check links, Mermaid, image paths, language switch links and `git diff --check`.
