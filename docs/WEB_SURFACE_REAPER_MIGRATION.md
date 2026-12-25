# Reaper web surface migration

Each HTML entry point has a Reaper `.rpr` semantic scene beside the compatibility source under `web-surfaces/`.

A scene records stable node IDs, semantic regions, headings, accessible control names, focus order, action kinds and explicit capability requirements. `validate()` delegates to the canonical `reaper.native-ui.scene.v1` validator.

**Cutover boundary:** HTML is retained for the current deployment path. The browser renderer/WASM bridge and generated HTML exporter are not yet at parity, so deleting the HTML now would break existing routes. Retire the compatibility copy only after renderer, interaction, accessibility and visual-parity gates pass.

Inventory: 9 HTML paths, 9 unique source blobs.
