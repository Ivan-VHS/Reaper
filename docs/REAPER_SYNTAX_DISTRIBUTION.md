# Reaper syntax distribution — Ghost & Cable

**Grammar:** source.reaper  
**Source extension:** .rpr  
**Theme:** Reaper — Ghost & Cable  
**Status:** editor/browser/terminal adapters and a platform-neutral UI design system are in the feature branch; store publication and GitHub Linguist upstream acceptance are not claimed.

## Expanded syntax spectrum

The shared dark editor palette now follows the full GHOST CABLE / LEGACY FUTURE color system:

| Scope | Color | Semantic role |
|---|---|---|
| Declarations | #73C2F0 | Harper spectral blue |
| Control flow | #E17A70 | Shanks scarlet |
| Import / export | #D5B477 | Ging khaki-gold |
| Reserved / catalog-only words | #BD927E | Warm alloy; not guaranteed executable |
| Types | #9DD7E7 | Cold steel-cyan |
| Functions | #E4B17B | Cable copper |
| Built-ins | #E7C77C | XP hardware gold |
| Strings | #AFC58A | Tactical field green |
| Numbers | #F0BD72 | Cable amber |
| Constants | #91D4C3 | Cool green-cyan |
| Operators | #D98C8A | Oxide red |
| Punctuation | #B1BEC7 | Titanium |
| Comments | #91A0AA | Muted alloy |
| Invalid / lexical error | #FF9C94 | High-visibility warning |

Dark editor background is #080E14. Each dark token foreground has been selected for high contrast against that background. Light and high-contrast product UI tokens live in design-system/ghost-cable/tokens.v1.json; the current VS Code grammar theme is intentionally a dark code theme.

## Shared product design system

The desktop/mobile UI foundation is in design-system/ghost-cable:
- tokens.v1.json: five archetype palettes, dark/light/high-contrast semantic roles, typography, shape, spacing, density, breakpoints, motion and interaction tokens.
- tokens.css: platform-neutral CSS theme and accent variables.
- components.css: responsive shell, navigation rail, mobile bottom command bar, taskbar, title chrome, cards, inputs, alerts, tabs, lists, menus and overlay primitives.
- preview.html: desktop-to-mobile responsive specimen.
- README.md: Pocket PC / Windows Mobile 2003 and Windows XP heritage rules, 2026 interaction rules, component usage and accessibility boundaries.

The visual references inform color and tone only; the package does not include character artwork, logos or copied assets. Keep the common shell graphite / spectral-blue. Use one persona accent at a time; keep semantic status colors reserved for actual feedback.

See design-system/ghost-cable/README.md for desktop, tablet and mobile composition rules.

## Visual language

The palette combines the Illusive Man / Jack Harper’s command blue, Cable's tactical olive and warm metal, Ging's exploratory forest and khaki, Shanks' restrained crimson and gold, and XP's bright shell chrome. It is an original palette inspired by broad visual cues, not copied character artwork or logos.

## Included integrations

### VS Code

Open editors/vscode as the extension folder and install from location, or use it as an Extension Development Host. Open a .rpr file and choose the Reaper — Ghost & Cable theme. The package preserves the established most language ID and both .rpr / .most file associations for compatibility, while attaching the Reaper source.reaper TextMate grammar to that language mode.

### TextMate-compatible editors and JetBrains IDEs

The TextMate grammar is editors/vscode/syntaxes/reaper.tmLanguage.json; the matching shared color theme is editors/textmate/Reaper-Ghost-Cable.tmTheme. TextMate, Sublime Text and other TextMate-compatible editors can load the grammar as a language bundle and import the .tmTheme color theme. JetBrains IDEs that ship the TextMate Bundles feature can register the grammar through Settings → Editor → TextMate Bundles; editor-specific steps and bundled plugin versions vary by IDE.

For Sublime Text, copy editors/sublime/Reaper.sublime-syntax into the user Packages/User directory. For bat, place the same file in the configured syntax directory and map the extension with: bat --map-syntax '*.rpr:Reaper' program.rpr.

### Vim and Neovim

Add editors/vim to runtimepath, or copy its ftdetect/reaper.vim and syntax/reaper.vim files into the equivalent user runtime directories. Add colors/reaper-ghost-cable.vim to the Vim colors directory and select :colorscheme reaper-ghost-cable for the matching palette.

### Browsers

Load editors/browser as an unpacked extension in Chromium-based browsers. In Firefox, load manifest.json through about:debugging for a temporary development install. It highlights tagged Reaper code blocks, .rpr pages and high-confidence snippets rendered as HTML code. The content script is local-only and has no remote service. For privacy, users may narrow the extension's site access in browser settings.

Browser extension source is not automatically installed by pushing this repository. Chrome Web Store, Edge Add-ons, Opera Add-ons and Firefox AMO publication each require a separate package, account/policy review and signing/publishing workflow. Safari needs a native Safari Web Extension packaging step.

### Terminal and static documentation

Install Pygments in the environment where syntax coloring is required, then use: python editors/pygments/highlight_reaper.py program.rpr. Documentation generators using Pygments should register ReaperGhostCableLexer as a lexer and use the reaper code-fence language name. The exact configuration depends on Sphinx, MkDocs or the host static-site generator.

## GitHub: important platform boundary

GitHub.com uses GitHub Linguist to detect language and selects a TextMate-compatible grammar from its own maintained language registry. GitHub does not load an arbitrary .tmLanguage.json file from a repository as that repository's custom highlighter. A .gitattributes override can select a language Linguist already knows; it cannot independently publish a new grammar to GitHub.com.

The local grammar and extension are ready to serve as the basis of a Linguist contribution. Native GitHub highlighting for .rpr requires a separate upstream contribution to github-linguist/linguist (language definition, sample, grammar mapping and tests) and acceptance/deployment by GitHub. Until then, use the browser extension on GitHub pages for local client-side highlighting.

## Semantic boundary

The grammar follows docs/REAPER_LANGUAGE_GRAMMAR_V1.md and the profile aliases in reaper/syntax_profiles.py. Blue declaration scopes, red control scopes and gold import scopes identify the implemented core words. Muted brown identifies catalog/reserved words which do not automatically become valid statements. Highlighting is presentation only: it does not parse, type-check, execute or grant capabilities. The installed LSP remains a separate service and this VS Code package does not auto-launch it.
