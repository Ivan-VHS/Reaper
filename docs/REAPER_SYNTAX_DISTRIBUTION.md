# Reaper syntax distribution — Ghost & Cable

**Grammar:** `source.reaper`  
**Source extension:** `.rpr`  
**Theme:** Reaper — Ghost & Cable  
**Status:** editor/browser/terminal adapter sources are included; store publication and GitHub Linguist upstream acceptance are not claimed.

## Visual language

The theme translates two character references into one restrained developer palette:

| Role | Color | Use |
|---|---|---|
| Ghost blue | `#57B9FF` | Implemented Reaper control words and declarations |
| Cold cyan | `#83C8D7` | Language constants |
| Cable olive | `#92A76C` | String literals |
| Cable amber | `#E2AE5C` | Numeric literals |
| Cybernetic steel | `#91B8C9` | Types and typed names |
| Copper hardware | `#E4A56D` | Functions and built-ins |
| Oxide red | `#C96D64` | Operators |
| Graphite silver | `#D5DCE2` | Identifiers and normal source text |
| Reserved amber-brown | `#C47B55` | Catalogued/reserved syntax not guaranteed by the implemented parser |
| Muted alloy | `#71818F` | Comments |
| Graphite | `#0B1015` | Editor and terminal background |

The reference is The Illusive Man (called «Призрак» in Russian Mass Effect localization) and Cable in *Deadpool 2*: black/graphite tailoring, cold blue light, tactical olive, dark metal and warm hardware accents. This is an original palette inspired by those broad color cues, not copied character artwork or logos.

## Included integrations

### VS Code

Open `editors/vscode` as the extension folder and install from location, or use it as an Extension Development Host. Open a `.rpr` file and choose the **Reaper — Ghost & Cable** theme. The package preserves the established `most` language ID and both `.rpr` / `.most` file associations for compatibility, while attaching the new Reaper `source.reaper` TextMate grammar to that language mode.

### TextMate-compatible editors and JetBrains IDEs

The TextMate grammar is `editors/vscode/syntaxes/reaper.tmLanguage.json`; the matching shared color theme is `editors/textmate/Reaper-Ghost-Cable.tmTheme`. TextMate, Sublime Text and other TextMate-compatible editors can load the grammar as a language bundle and import the `.tmTheme` color theme. JetBrains IDEs that ship the TextMate Bundles feature can register the grammar through **Settings → Editor → TextMate Bundles**; editor-specific steps and bundled plugin versions vary by IDE.

For Sublime Text, copy `editors/sublime/Reaper.sublime-syntax` into the user `Packages/User` directory. For `bat`, place the same file in the configured syntax directory and map the extension with:

```sh
bat --map-syntax '*.rpr:Reaper' program.rpr
```

### Vim and Neovim

Add the `editors/vim` directory to `runtimepath`, or copy its `ftdetect/reaper.vim` and `syntax/reaper.vim` files into the equivalent user runtime directories. Add `colors/reaper-ghost-cable.vim` to the Vim colors directory and select `:colorscheme reaper-ghost-cable` for the matching palette.

### Browsers

Load `editors/browser` as an unpacked extension in Chromium-based browsers. In Firefox, load `manifest.json` through `about:debugging` for a temporary development install. It highlights tagged Reaper code blocks, `.rpr` pages and high-confidence snippets rendered as HTML code. The content script is local-only and has no remote service. For privacy, users may narrow the extension's site access in browser settings.

Browser extension source is not automatically installed by pushing this repository. Chrome Web Store, Edge Add-ons, Opera Add-ons and Firefox AMO publication each require a separate package, account/policy review and signing/publishing workflow. Safari needs a native Safari Web Extension packaging step.

### Terminal and static documentation

Install Pygments in the environment where syntax coloring is required, then use the repository lexer:

```sh
python editors/pygments/highlight_reaper.py program.rpr
```

The `editors/sublime/Reaper.sublime-syntax` grammar can be registered in `bat`. Use `python editors/pygments/highlight_reaper.py program.rpr` for ANSI-colored terminal output (requires Pygments). Documentation generators using Pygments should register `ReaperGhostCableLexer` as a lexer and use the `reaper` code-fence language name. The exact configuration depends on Sphinx, MkDocs or the host static-site generator.

## GitHub: important platform boundary

GitHub.com uses GitHub Linguist to detect language and selects a TextMate-compatible grammar from its own maintained language registry. GitHub does not load an arbitrary `.tmLanguage.json` file from a repository as that repository's custom highlighter. A `.gitattributes` override can select a language Linguist already knows; it cannot independently publish a new grammar to GitHub.com.

The local grammar and extension are ready to serve as the basis of a Linguist contribution. Native GitHub highlighting for `.rpr` requires a separate upstream contribution to `github-linguist/linguist` (language definition, sample, grammar mapping and tests) and acceptance/deployment by GitHub. Until then, use the browser extension on GitHub pages for local client-side highlighting.

## Semantic boundary

The grammar follows `docs/REAPER_LANGUAGE_GRAMMAR_V1.md` and the profile aliases in `reaper/syntax_profiles.py`. Blue scopes identify implemented core words. Brown scopes identify catalog/reserved words which do not automatically become valid statements. This is presentation only: highlighting does not parse, type-check, execute or grant capabilities to source code. The installed LSP remains a separate service and this VS Code package does not auto-launch it.
