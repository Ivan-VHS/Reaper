# VHS Type Foundry 150 — application integration

This repository uses the central, versioned font source in **Ivan-VHS/DAK**. The DAK project is the single source of truth; do not fork or hand-edit separate font copies in individual applications.

## Install into the application asset tree

After the central DAK pull request [#563](https://github.com/Ivan-VHS/DAK/pull/563) is merged and the **Build VHS Type Foundry 150** workflow completes, run:

```bash
python scripts/install_vhs_type_foundry.py --destination assets/type-foundry
```

The installer downloads the package from the DAK repository, validates its manifest and exact 150 TTF / 150 WOFF2 counts, then installs it locally. It uses only Python's standard library. If the DAK build is not published yet, rerun after the central workflow succeeds.

## Web UI

Load the local stylesheet (adjust the relative path to your bundle):

```html
<link rel="stylesheet" href="./type-foundry/fonts.css">
<h1 class="vhs-font-001 vhs-display">Product identity</h1>
```

Use the `.vhs-font-001` … `.vhs-font-150` classes or the family names from `catalog.json`. Bundle the selected WOFF2 files with the app; do not use a runtime CDN.

## Native UI

- **Qt:** register the selected local TTF with `QFontDatabase::addApplicationFont(path)`; retrieve its family using `applicationFontFamilies(id)`.
- **Win32:** use `AddFontResourceExW(path, FR_PRIVATE, nullptr)` for process-private registration and remove it with `RemoveFontResourceExW` during shutdown.
- **Other toolkits:** use the platform's application-private font registration API and package only the required files.

## Design and accessibility policy

Use these faces for wordmarks, splash screens, hero titles, section headers and short labels. Keep paragraphs, forms, tables, code and dense navigation in a well-tested UI family. Load only the styles actually used by the application. Test Cyrillic fallback, clipping, font metrics and 100%, 125%, 150% and 200% DPI/scaling.

The package is distributed under the SIL Open Font License 1.1; retain `OFL.txt` when redistributing the font software. Font outlines are an original procedural display release. Native-speaker proofing, detailed kerning/hinting and application-specific QA remain required before treating a face as production body typography.
