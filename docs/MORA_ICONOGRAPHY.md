# MORA Iconography v1

The MORA sprite contains 24 reusable 24×24 vector symbols: navigation, workspace, terminal, transport, status, device, audio, evidence, command, privacy and common actions.

## Geometry and rendering

- Canonical viewBox: 24×24; stroke: 1.8 logical px; round caps and joins.
- Use `currentColor` so product accents and accessible states come from semantic tokens.
- Keep icons optically centered with 2 px safe margins. Do not stretch non-uniformly.
- Use a bevel/highlight on the icon container, not in the glyph geometry; this keeps silhouettes crisp at 16, 20 and 24 px.
- Standard sizes: 16 px inline, 20 px controls, 24 px navigation, 32 px dashboard feature marks.
- Status glyphs are always paired with a textual status. Color is never the only carrier of meaning.
- Interactive icon controls use at least 44×44 px hit targets and the 2 px MORA focus ring.

## Web usage

```html
<svg class="mora-icon" aria-hidden="true"><use href="/assets/identity/mora-icons.svg#mora-home"></use></svg>
```

Use an accessible label on the containing button or link; do not duplicate an icon's decorative name in the accessible tree.
