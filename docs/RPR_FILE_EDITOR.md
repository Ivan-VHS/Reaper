# Reaper Studio — RPR File Editor

The RPR File Editor is a dedicated multi-document source editor hosted inside Reaper Studio. It edits Reaper language `.rpr` source files; it is not an editor for unrelated DAW session formats.

## Open

- Start Reaper Studio and choose **Internal Products → RPR File Editor**.
- Use the **RPR Editor** toolbar action.
- Press `Ctrl+Shift+R` to open the editor.
- When the active Studio document is a `.rpr` file, the editor opens that file after saving any pending changes in the main Studio buffer.

## Editing

The editor provides multiple document tabs, UTF-8 file loading and saving, syntax highlighting from Reaper's existing language service, search, a formatter and a diagnostics panel.

| Action | Shortcut |
|---|---|
| New document | Ctrl+N |
| Open `.rpr` | Ctrl+O |
| Save | Ctrl+S |
| Save as | Ctrl+Shift+S |
| Find | Ctrl+F |
| Check syntax and types | F5 |
| Format | Ctrl+Shift+F |

`Check` calls the canonical Reaper parser and type checker. It does not use an editor-specific grammar. Double-click a diagnostic to move the caret to its source line.

Formatting uses the existing `neo-modern` formatter profile. It changes whitespace only; review the result before saving.

## File safety and limits

- UTF-8 and UTF-8-with-BOM input are accepted; saves are normalized to UTF-8 with LF line endings.
- The editor limits one document to 2 MiB.
- Saves use a temporary file in the target directory, flush the data, and atomically replace the destination.
- Symbolic-link inputs and save targets are refused.
- Documents are never executed implicitly. Use Reaper Studio's explicit Run command when execution is intended.

The standalone executable and installer are produced by the repository's `desktop-build.yml` release pipeline. A release is only considered published after the tag-triggered qualification and platform build jobs complete.