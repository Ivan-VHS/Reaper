# Clo Reaper Studio — Material Instrument Redesign v1.3

**Status:** native Tk material implementation  
**Host:** existing Clo Reaper Studio desktop application  
**Scope:** command deck, nameplate, project bay, editor bezel, output bus and status strip

## Visual correction

The previous pass changed the theme colors and a few ttk style declarations, but the live screenshot remained a conventional flat desktop IDE. That did not meet the requested material-led direction. This revision replaces the critical controls and panel shells with custom-drawn Tk widgets.

The visual hierarchy now has a visible three-dimensional structure:

1. **Hardware chassis:** a dark alloy frame with a brushed face, metallic edge, highlight rail and recessed shadow.
2. **Instrument command deck:** physical rectangular keycaps with a raised default face, downward pressed displacement, edge bevel, signal lamp, pointer hover, keyboard activation and visible focus.
3. **Optical support panels:** cool blue-grey glass-like service surfaces with a reflective band and a separate border. They are opaque, restrained optical treatments, not fake transparent editor surfaces.
4. **Recessed code well:** a darker editor bezel, inner shadow and independent gutter. Source text stays on a high-contrast matte surface.
5. **Engraved identity and state rails:** monospaced technical descriptors, small signal-yellow inlays and sunken cursor/status readouts.

## Where the ten style directions are used

| Direction | Concrete implementation |
|---|---|
| Neumorphism / Soft UI | Raised face and lower shadow on controls; pressed controls move into the face. Edges stay explicit. |
| Claymorphism | Reserved for soft, non-critical empty-state decoration; it does not turn the code editor into a toy interface. |
| Glassmorphism | Custom-drawn cool glass support panels and the header/output rail. The code and log surfaces remain opaque. |
| Liquid Glass | Optical highlight and reflective-strip language is represented with bounded native drawing. True refraction and live backdrop distortion require a separate GPU compositor and are not claimed here. |
| Frutiger Aero | Cool cyan-blue optical highlights and clean glass facets temper the warm signal metal palette. No scenic wallpaper or glossy clutter. |
| Tactile Minimalism | A restrained number of high-contrast materials, purposeful controls, tight alignment and no decorative background clutter. |
| Industrial / Hardware UI | The main language: machined panel edges, physical command keycaps, status lamps and monospaced panel labels. |
| Retro-Futurism / Cassette Futurism | Signal-yellow inlays, engraved labels and discrete instrument indicators. |
| Paper & Editorial Craft | Compact section labels, a clear typography ladder and source metadata read like an engineering publication rather than a dashboard. |
| Spatial / 2.5D Diorama | Layered chassis → raised work surfaces → inset editor/output regions. Depth is structural rather than parallax animation. |

## Real interaction behavior

- `HardwareButton` is a real focusable Tk Canvas widget. Pointer-down depresses the keycap; pointer-up inside invokes the supplied command. Space and Enter trigger the same command.
- Existing Clo Reaper Studio command callbacks remain the source of behavior. The material layer introduces no mock commands or simulated compiler state.
- Focus is drawn independently of hover; moving away while pressed cancels the visual depression and does not fire the action.
- Toolbar commands wrap into multiple rows when the available desktop width narrows, instead of disappearing beyond the 16:9 window.
- All material widgets receive the active theme palette when the user changes theme.
- Panel textures and optical reflections are bounded Canvas geometry; they do not introduce a runtime UI dependency or background animation.

## Material tokens

The theme now contains explicit tokens for:
- metal shadow, edge, top/bottom face, high and low bevels;
- glass top/bottom, border and reflective glint;
- editor background, bezel and gutter;
- signal top/bottom and signal ink;
- danger-control top/bottom.

Dark variants retain the black / white / signal-yellow identity, with alloy graphite and cool glass. Light variants use warm paper-white metal faces with the same signal action language. The existing WCAG text-pair validator remains authoritative.

## Technical boundary

The host uses Tk Canvas drawing; it does not provide physically correct alpha compositing, lens refraction, GPU blur or dynamic parallax. The visual treatment is therefore a layered, opaque approximation with real widget interaction, not a claim that the stock Tk renderer has become a GPU compositor.

No Reaper grammar, compiler pass, runtime, LSP/DAP service, hardware boundary, project file format or privileged action was changed.

## Verification

Run:
```sh
python -m unittest tests.test_ui_materials tests.test_ui_theme tests.test_ui_theme_constitution tests.test_desktop_ergonomics tests.test_visual_system -v
python -m compileall -q reaper tests
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure -R native-ui-extent-geometry
```

A live Windows runner capture must be inspected before accepting the design. A physical 4K monitor sign-off remains separate from a regular hosted Windows screenshot.
