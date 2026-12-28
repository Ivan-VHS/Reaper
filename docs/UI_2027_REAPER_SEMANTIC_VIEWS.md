# Reaper UI 2027 — semantic product views

**Contract:** `ivhs.ui-2027.v1`  
**Source language:** Reaper `.rpr`  
**Renderer contract:** Reaper Graphics Minimums v1 + System Graphics Minimums v1  
**Reference desktop canvas:** 1600 × 900 logical pixels (16:9)  
**Canonical high-resolution review canvas:** 7680 × 4320 (8K, host-side capture profile)

## Portfolio

The portfolio contains nine independently composed product views:

| Product | Reaper source | Design intent |
|---|---|---|
| Pytyliki | `ui/2027/pytyliki_view.rpr` | Imperial Noir engineering workbench, components, diagnostics and build output |
| Reaper | `ui/2027/reaper_view.rpr` | Language IDE, source editor, diagnostics and Golden Runner |
| OPlague | `ui/2027/oplague_view.rpr` | Read-only device inventory, driver evidence and operator-reviewed change plan |
| VentuSample | `ui/2027/ventusample_view.rpr` | Crate / Chop / Print sample workstation, arrangement and mixer |
| DAK | `ui/2027/dak_view.rpr` | Mora desktop, application launcher and system snapshot |
| Kaskad | `ui/2027/kaskad_view.rpr` | Claim record, proof obligations and computational evidence |
| SAM | `ui/2027/sam_view.rpr` | Fail-closed merge queue, policy gates and dry-run journal |
| Kungen | `ui/2027/kungen_view.rpr` | Quiet Prism learning surface for Kihon, Kata, Bunkai and Renkei |
| Potreby | `ui/2027/potreby_view.rpr` | Eight-cell tactical planning board and combo inspector |

## Reusable source modules

The portfolio branch carries a versioned snapshot of:

- `ui/2027/frameworks/graphics_minimums.rpr`
- `ui/2027/frameworks/system_graphics_minimums.rpr`
- `ui/2027/frameworks/ivhs_ui_2027.rpr`

The first two are the existing Reaper Graphics Minimums v1 contracts. The small portfolio helper composes a consistent 16:9 window frame, title bar, controls, content surface and status bar. Product views then supply their own composition and theme identifier.

## Run and verify

From the Reaper repository root:

```sh
python -m reaper --check ui/2027/reaper_view.rpr
python -m reaper ui/2027/reaper_view.rpr
python -m unittest tests.test_ui_2027_views -v
```

Each product view checks its own scene-packet result, 16:9 geometry and explicit renderer boundary before emitting its success marker. The portfolio test executes all nine `.rpr` programs through the reference interpreter.

## Rendering boundary — important

These files build **validated semantic scene packets**. The packet state remains:

- `not_rendered`
- `native_host_adapter_required`
- `no_input_dispatch`

That is intentional. Reaper currently describes the view tree and its semantics; a native host adapter must still resolve the product theme, measure and lay out text, scale for DPI, draw pixels, publish accessibility, handle pointer/keyboard input and capability-check command dispatch.

The `.rpr` files do not pretend to run device management, system settings, sample rendering, game combat, research persistence or GitHub merge operations. Those remain owned by their application backends. The HTML previews remain useful browser fallbacks until their corresponding host renderers are connected.

## Design rules

- No neon effects; use high-contrast surfaces, restrained accents and clear typographic hierarchy.
- Use semantic theme roles, not arbitrary per-widget paint values.
- Preserve product identity: VentuSample's Crate / Chop / Print palette and Kungen's Quiet Prism theme are not overwritten by the shared shell.
- Use logical pixels at runtime; the native host owns per-monitor DPI conversion.
- Keep long content scrollable and reflow on short/narrow work areas instead of clipping it to preserve 16:9.
- Keep command keys declarative. A scene build never executes commands or reports synthetic success.
