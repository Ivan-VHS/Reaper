# Reaper Generative Studios

Seven independent Reaper-source generator engines are bundled as `reaper.generative`, including two native visual-model modules.

See [the architecture and capability guide](../../docs/GENERATIVE_STUDIOS_V1.md).

## Run

From the repository root:

```sh
python -m reaper --check applications/generative/workbench.rpr
python -m reaper applications/generative/workbench.rpr
python -m unittest tests.test_generative_studios -v
```

The workbench imports and executes every engine. The five sources are packaged under `reaper/generative/`; this directory contains the integrated workbench only.

This backend increment does not include five desktop/mobile GUIs, full OpenType/TrueType authoring, raster/PBR baking, audio rendering, speech synthesis or general-purpose 3D modeling. See the capability map for per-idea maturity.


## Native visual models

- **Monolith Vision XL** (`reaper/generative/monolithxl.rpr`) generates seeded cinematic vector environments: mountain ranges, city skylines, ocean/coast scenes, forests, deserts and night skies. Prompt features, palette selection, negative exclusions, dimensions and seed are validated in Reaper.
- **Hanami XL** (`reaper/generative/hanamixl.rpr`) generates anime-style character portraits and three-view front / three-quarter / profile turnaround sheets. It supports prompt-selected hair/eye/skin/outfit palettes, accessories and expression variants.

Both produce editable SVG from Reaper source, run offline, and are tested for deterministic output. They are useful native vector generators, not replacements at the visual-quality or model-architecture level of SDXL or Animagine: they do not include trained weights, a diffusion U-Net, text encoder or VAE. They must not be represented as photorealistic or learned image foundation models.
