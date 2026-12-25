# Local ImageForge model store

This directory is the default local model registry for Reaper ImageForge. Keep pretrained weights on the workstation; do not commit model weights, LoRA files or private training data to Git.

## Install a compatible Diffusers model

1. Obtain a model through a source and license that permit your intended use.
2. Place the complete local Diffusers model directory under this folder.
3. Keep its \`model_index.json\` and weight/config files intact.
4. Add an \`imageforge.json\` file next to \`model_index.json\` to declare the tasks and actual pipeline classes supported by the model.
5. Run \`reaper-imageforge models\` and check that the model appears with the expected task list.

Example for an SDXL model:

~~~text
models/image/
└── photoreal-sdxl/
    ├── model_index.json
    ├── unet/
    ├── vae/
    ├── text_encoder/
    ├── text_encoder_2/
    ├── tokenizer/
    ├── tokenizer_2/
    ├── scheduler/
    └── imageforge.json
~~~

Example \`imageforge.json\`:

~~~json
{
  "id": "photoreal-sdxl",
  "name": "Photoreal SDXL",
  "description": "Operator-installed photorealistic image model",
  "family": "diffusers",
  "license": "Record the actual model license here",
  "tasks": ["text2img", "img2img", "inpaint"],
  "pipelines": {
    "text2img": "StableDiffusionXLPipeline",
    "img2img": "StableDiffusionXLImg2ImgPipeline",
    "inpaint": "StableDiffusionXLInpaintPipeline"
  }
}
~~~

The pipeline names must be exported by the installed Diffusers version and must match the local weights. A text-to-image model is not automatically assumed to support image editing. The registry deliberately requires explicit task declarations.

## Model families and image quality

Different local weights can target photorealistic photography, anime, illustration, product visualization, architecture, textures, concept art and other visual domains. Install separate models or adapters for the styles you need. ImageForge does not invent or bundle pretrained weights: model quality, license, VRAM requirements and supported operations belong to the installed model.

## Optional ControlNet

Put a compatible local ControlNet model inside the selected model directory, for example \`controlnet/\`, and add \`"controlnet": "controlnet"\` to \`imageforge.json\`. Then declare the \`controlnet\` task and use a pipeline class compatible with the base model and ControlNet architecture.

## Storage

- Models: \`models/image/<model-id>/\`
- Generated PNGs and provenance sidecars: \`output/image/\`
- Duck OS default user store: \`~/.local/share/duck/models/image/\` and \`~/.local/share/duck/images/\`

The HTTP runtime loads models in offline-only mode and never downloads weights automatically.


## Curated local model installer

From the Reaper source checkout, install its image generation extras and inspect the actual workstation:

~~~sh
python -m pip install -e '.[imageforge]'
reaper-imageforge doctor
~~~

Install both supported starter models into Duck's user-local store:

~~~sh
reaper-imageforge --models-dir "$HOME/.local/share/duck/models/image" install --preset full
reaper-imageforge --models-dir "$HOME/.local/share/duck/models/image" models
~~~

The bundle is SDXL Base 1.0 (FP16 variant) plus Animagine XL 4.0 (anime-focused FP16 weights). The installer pins the upstream commit revision, validates the Diffusers directory and Safetensors weights, and writes the local model manifests. It requires an appropriate GPU and free disk space; see the Reaper ImageForge guide for the precise preflight rules. Review both CreativeML Open RAIL++-M licenses before use.
