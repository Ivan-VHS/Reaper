# Reaper Generative Studios v1

**Contract:** `reaper.generative-studios.manifest.v1`  
**Source language:** Reaper `.rpr`  
**Package:** `reaper.generative`  
**Status:** seven-source backend increment; not a full GUI product release

## 1. Purpose and repository ownership

This increment maps the user-supplied catalogue of 100 generator concepts into five catalogue engines plus two native visual-model engines. The engines are written in Reaper source and share Reaper's existing lexer, parser, module loader and reference runtime. Python is used only by the existing test harness and package/build integration; the generation algorithms and value contracts in this increment are Reaper `.rpr` modules.

| Product | Source IDs | Responsibility |
|---|---:|---|
| **Glyphloom** | 1–20 | Glyph geometry, bitmap glyph SVG, typographic metrics, kerning and anchors |
| **Markforge** | 21–40 | Icon geometry, identicons, heraldry, signs, stamps, cursors and symbol records |
| **Surfacecraft** | 41–60 | Procedural noise, repeat-ready vector tiles, halftone, heightmaps and surface/material contracts |
| **Diagramica** | 61–80 | Graphs, chart geometry, timelines, palettes, grids, constellations and visual layouts |
| **Kinetica** | 81–100 | Note-event plans, ADSR, motion, particles, parametric mesh output and shader templates |

Product names are independent from the platform and each module has a stable product ID. The seven `.rpr` sources are packaged in `reaper.generative`; their release manifest and the 100-item coverage matrix ship beside them.

## 2. Build and run

From the repository root:

```sh
python -m reaper applications/generative/workbench.rpr
python -m unittest tests.test_generative_studios -v
python -m compileall -q reaper tests
python -m pip wheel . --no-deps --wheel-dir dist
```

The workbench imports all five modules and executes positive and negative checks under the Reaper tree-walk runtime. A successful run prints:

```text
GENERATIVE_STUDIOS_V1_OK
```

The Python unit test verifies the source workbench, five-product manifest, complete 100-record coverage map and the absence of implicit privileged/host execution calls in the generator sources.

The modules are plain Reaper source files. A Reaper program imports a module using the normal language import mechanism and calls its exported functions:

```reaper
import "../../reaper/generative/glyphloom.rpr" as glyphloom

make bitmap := [[0, 1, 0], [1, 1, 1], [0, 1, 0]]
make result := glyphloom["glyphloom_bitmap_svg"](bitmap, 8, "#000000")
assert(result[0] == "OK", "glyph generation failed")
emit result[1]
```

The wheel includes `*.rpr` and `*.json` package data under `reaper.generative`. A host application should resolve that package resource to a trusted local path before passing it to the Reaper module loader.

## 3. Engines and operations

### Glyphloom

Implemented operations:

- `glyphloom_bitmap_validate` and `glyphloom_bitmap_svg`: validate rectangular 1-bit glyph matrices and emit vector SVG.
- `glyphloom_variable_axes`: validate bounded weight, width, slant and grain coordinates.
- `glyphloom_font_metrics`: validate UPM and vertical metrics.
- `glyphloom_kerning_pairs` and `glyphloom_text_advance`: validate kerning pairs and calculate a string advance from caller-supplied glyph indices/advances.
- `glyphloom_stencil_validate`: validate bridge coordinates against an occupied bitmap.
- `glyphloom_modular_grid`, `glyphloom_handwriting_profile`, `glyphloom_diacritic_anchor`, `glyphloom_specimen_record`: bounded geometry and design metadata.

Boundary: this is a glyph/metrics engine increment, not a complete font editor. It does not parse arbitrary font binaries, write OpenType/TrueType files, perform Unicode shaping or generate complete outlines from photographs/handwriting. Those operations need glyph-outline, raster/vector import, shaping and font-container adapters plus dedicated conformance data.

### Markforge

Implemented operations:

- `markforge_shape_svg` and `markforge_icon_set`: closed-vocabulary shape/icon SVG.
- `markforge_identicon`: repeatable, seed-driven symmetric SVG identicons.
- `markforge_heraldic_shield`: shield vector primitives.
- `markforge_road_sign`, `markforge_stamp_record`, `markforge_badge`: bounded sign/stamp/award contracts.
- `markforge_avatar_initials`, `markforge_schematic_symbol`, `markforge_custom_cursor`, `markforge_symbol_table`, `markforge_watermark_grid`: input validation and structured design records.

Boundary: this does not yet encode QR/barcode symbologies, produce platform cursor packages, provide full emoji/music/math symbol libraries or implement a universal path boolean engine. The SVG functions use a closed palette and geometry vocabulary; free-form text is not interpolated into generated SVG markup.

### Surfacecraft

Implemented operations:

- `surfacecraft_noise_field`: deterministic, seed-controlled bounded scalar field.
- `surfacecraft_pattern_svg`: tile-oriented vector patterns (`dots`, `checker`, `diagonal`, `diamond`, `weave`).
- `surfacecraft_heightmap_validate` and `surfacecraft_heightmap_preview`: rectangular 8-bit height grid validation and SVG preview.
- `surfacecraft_halftone_svg`: bounded intensity matrix to dot SVG.
- `surfacecraft_material_contract`: PBR channel/dimension/bit-depth validation.
- `surfacecraft_damage_profile`, `surfacecraft_wave_profile`, `surfacecraft_frame_svg`, `surfacecraft_laser_path_validate`: bounded material, wave, border and fabrication-path contracts.

Boundary: PBR output in this increment is a material manifest, not five baked raster images. There is no PNG/TIFF writer, GPU texture baker, physical material scanner, procedural natural-material model, laser-driver dispatch or G-code emitter. The returned vector pattern is a tile asset; downstream layout/renderers control repeat placement.

### Diagramica

Implemented operations:

- `diagramica_graph_validate` and `diagramica_topological_order`: stable graph validation and cycle rejection for synchronous edges.
- `diagramica_graph_svg`, `diagramica_chart_svg`: bounded SVG geometry for graphs and integer-series charts.
- `diagramica_timeline_validate`: validates time-bounded event/track records.
- `diagramica_layout_grid`, `diagramica_palette_tokens`, `diagramica_poster_layout`, `diagramica_mindmap_layout`: layout and design-token records.
- `diagramica_snowflake_svg`, `diagramica_constellation_svg`: deterministic symmetric/point-and-edge vector diagrams.
- `diagramica_visual_password`: deterministic visual symbol sequences for demonstration only.

Boundary: visual symbol sequences are not cryptographic passwords or authentication factors. Palette validation is not a WCAG contrast certification. The graph SVG is a bounded layout primitive, not a general-purpose automatic diagramming application. The current maze, L-system/fractal vegetation and full sketchnote engines remain outside the implemented slice.

### Kinetica

Implemented operations:

- `kinetica_envelope_validate` and `kinetica_envelope_value`: validated ADSR envelope values at a requested time.
- `kinetica_melody_events`: seeded major/minor/pentatonic note-event plans with BPM, pitch, velocity and duration.
- `kinetica_sfx_profile`, `kinetica_voice_profile`: SFX/voice parameter records.
- `kinetica_motion_keyframes` and `kinetica_ease_value`: bounded keyframes and deterministic easing.
- `kinetica_particle_system`: seeded particle initial-state records.
- `kinetica_cube_obj`: actual Wavefront OBJ text for a parametric cube.
- `kinetica_shader_source`: fixed fragment-function templates for grayscale, invert, posterize and threshold.
- `kinetica_brush_profile`, `kinetica_storyboard_layout`, `kinetica_neon_sign_profile`: bounded design profiles/layouts.

Boundary: note events are not audio playback or a serialized MIDI file. SFX and voice records do not render samples or synthesize speech. Particles are initial states, not a live simulation. The OBJ primitive is a cube, not a general parametric CAD system. Shader strings are templates and are not compiled or run by this module.

## 4. Coverage of the original 100 ideas

The machine-readable map is `reaper/generative/capability-map.v1.json`. Every original idea has its own stable numeric ID, assigned product, source module, API (where one exists) and maturity state.

| State | Count | Meaning |
|---|---:|---|
| `implemented_core` | 17 | Executable deterministic operation covered by the Reaper smoke workbench |
| `partial` | 57 | A bounded primitive or descriptor exists, but the complete product capability does not |
| `adapter_required` | 9 | Requires a real font, media, image, provider or device adapter |
| `not_implemented` | 17 | No executable implementation is included in this increment |

Do not interpret a registry entry, parameter profile or schema as a completed product feature. Before changing a status to `implemented_core`, add a positive test, meaningful negative tests, deterministic boundary tests and the real end-to-end operation. For file formats, test the emitted file with an independent parser/consumer.

## 5. Security, determinism and resource boundaries

- All current generators are pure Reaper functions over caller-owned input values. They do not open files, invoke a shell, access the network, load native libraries, write devices or request privilege.
- Generated SVG uses fixed element/geometry templates and closed color vocabularies. User-controlled labels are kept in data records rather than injected into SVG markup.
- Variable collection sizes and coordinate ranges are bounded in each exported contract.
- Seeded generators use a fixed integer recurrence, so the same seed and inputs produce the same output under the supported Reaper reference runtime.
- Host-backed operations must be added through explicit, versioned capability contracts and a trusted adapter. Do not add implicit disk/network/audio/device authority to these source modules.
- The workbench currently verifies the tree-walk reference runtime. It does not claim bytecode VM parity or native C17 parity.

## 6. Remaining productization work

The remaining work is not cosmetic: complete font container/shaping, raster image generation, material baking, QR/barcode encoding, audio DSP and file rendering, speech providers, MIDI serialization, general mesh/3D tooling, GPU shader execution, advanced diagrams and the 17 currently unimplemented concepts. Each needs a concrete module, a versioned I/O contract, bounded resource behavior, trusted host boundary where required, positive/negative tests and generated-artifact validation.

The current increment is a usable Reaper-native algorithmic foundation and a reproducible coverage ledger. It must not be described as five feature-complete desktop applications until the remaining engines, application shells and adapters exist.


## 7. Native visual model extensions

Two additional source-language engines extend this family without changing the original 100-idea catalogue:

| Product | Reaper source | Current output |
|---|---|---|
| **Monolith Vision XL** | `reaper/generative/monolithxl.rpr` | Prompt-conditioned, seeded cinematic environment SVG: skyline, mountains, ocean, forest, desert and night compositions |
| **Hanami XL** | `reaper/generative/hanamixl.rpr` | Prompt-conditioned anime character SVG portraits, expression variants and front / three-quarter / profile sheets |

These are complete within their declared vector-generation scope and run in the Reaper reference interpreter. They are not SDXL/Animagine-class foundation models: no learned diffusion weights, convolutional U-Net, text encoder or VAE is present. Output is editable SVG, not photorealistic raster output. CI exercises both modules in `tests/native_image_models.rpr` and the integrated workbench.
