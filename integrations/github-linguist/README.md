# GitHub Linguist contribution kit — Reaper

This folder prepares a narrowly scoped upstream contribution for native GitHub language detection and code rendering.

## Proposed language entry

Add this entry alphabetically to \`lib/linguist/languages.yml\` in github-linguist/linguist. The upstream repository generates its internal language ID; do not invent one.

\`\`\`yaml
Reaper:
  type: programming
  color: "#C792EA"
  extensions:
    - ".rpr"
  tm_scope: source.reaper
  ace_mode: text
  aliases:
    - RPR
\`\`\`

The existing MOST compatibility extension remains \`.most\` in this project's own editor registration. The upstream Reaper definition should initially claim only \`.rpr\` to avoid taking another language's extension.

## Grammar and sample

- TextMate scope: \`source.reaper\`
- Grammar: \`editors/textmate/Reaper.tmLanguage.json\`
- Realistic sample: \`integrations/github-linguist/sample.rpr\`

The Linguist maintainers require evidence of sufficient extension usage before adding new filename extensions. They also require a compatible grammar license and representative source samples. Follow the current \`github-linguist/linguist\` contribution guide and run its grammar import and cross-validation scripts. The \`language_id\` is generated upstream.

## What this kit does not claim

Adding these files to this repository does not activate GitHub.com's syntax renderer. GitHub must accept and deploy the upstream Linguist change first. Until then, use the Reaper browser extension for local GitHub/Gist highlighting.

Reference: https://github.com/github-linguist/linguist/blob/main/AGENTS.md
