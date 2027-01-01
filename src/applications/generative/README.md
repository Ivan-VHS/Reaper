# Reaper Generative Studios

Five independent Reaper-source generator engines are bundled as `reaper.generative`.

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
