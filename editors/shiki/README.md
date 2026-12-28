# Reaper Spectrum for Shiki

Shiki uses TextMate grammar scopes, so the canonical grammar is reused rather than maintaining a second syntax definition.

## Register the grammar

Copy or import \`editors/textmate/Reaper.tmLanguage.json\` and register it as a custom language:

\`\`\`ts
import { createHighlighter } from "shiki";
import reaperGrammar from "../textmate/Reaper.tmLanguage.json";

const reaper = {
  ...reaperGrammar,
  id: "reaper",
  aliases: ["rpr", "most"],
};

const highlighter = await createHighlighter({
  langs: [reaper],
  themes: [
    "github-dark",
    "github-light",
    // Or register the Reaper Spectrum theme exported by this repository.
  ],
});

const html = highlighter.codeToHtml(source, {
  lang: "reaper",
  theme: "github-dark",
});
\`\`\`

The TextMate grammar publishes the canonical `source.reaper` scope and stable child scopes across VS Code, TextMate-compatible editors and Shiki. Use the theme token mappings in \`editors/vscode/themes/reaper-mora-dark-color-theme.json\` and \`reaper-mora-light-color-theme.json\` for a consistent light/dark appearance.

Shiki's custom language registration is documented at https://shiki.matsu.io/guide/load-lang. This adapter is a local integration recipe; Shiki does not automatically include Reaper as a built-in grammar until its language registry accepts it.
