# Reaper Spectrum — browser and web-editor integrations

Reaper Spectrum is a semantic token contract, not a single vendor theme. The same role names and light/dark palettes are published for the following web surfaces.

| Surface | Adapter | How it integrates |
|---|---|---|
| PrismJS | \`editors/prism/\` | Grammar and CSS token theme |
| highlight.js | \`editors/highlightjs/reaper.js\` | Language module |
| Monaco / VS Code Web | \`editors/monaco/reaper.ts\` | Monarch tokenizer and theme registration |
| CodeMirror 6 | \`editors/codemirror/reaper.ts\` | StreamLanguage and HighlightStyle |
| Shiki | \`editors/shiki/README.md\` | Existing TextMate grammar and theme |
| GitHub / Gist | \`editors/browser/\` | Local browser extension on supported source pages |
| VS Code desktop | \`editors/vscode/\` | TextMate grammar and MORA / Spectrum token themes |

## Role contract

- \`declaration\` — \`#C792EA\` dark / \`#70409B\` light
- \`control\` — \`#FF9E64\` / \`#A94D20\`
- \`function\` — \`#82AAFF\` / \`#285AA5\`
- \`type\` — \`#56D6C9\` / \`#08766F\`
- \`string\` — \`#C3E88D\` / \`#426E1D\`
- \`constant\` — \`#FFCB6B\` / \`#875C00\`
- \`number\` — \`#F78C6C\` / \`#A64D20\`
- \`import\` — \`#B4A0F5\` / \`#5B4A9E\`
- \`reserved\` — \`#B7A1C8\` / \`#73577F\`
- \`builtin\` — \`#4FC1FF\` / \`#006D9E\`
- \`operator\` — \`#D6DEEB\` / \`#34465D\`
- \`pipeline\` — \`#56D6C9\` / \`#08766F\`
- \`comment\` — \`#A1ADB8\` / \`#596A73\`

Use \`reaper/syntax_spectrum.py\` as the native palette authority. Theme files are generated/maintained adapters of that source. Reserved catalogue words stay visually distinct from implemented grammar; highlighting never grants parser or runtime support.

## Deployment boundary

A repository can supply adapters and packaging, but it cannot force third-party sites to enable a language. Each platform must accept the corresponding plugin, grammar or upstream contribution. The GitHub Linguist proposal is tracked in \`integrations/github-linguist/\`; no GitHub Marketplace, Chrome Web Store, JetBrains Marketplace or GitLab server deployment is claimed until those publishers accept and release the integration.
