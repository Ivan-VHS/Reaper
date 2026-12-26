# Reaper Visual Intelligence v1

## Purpose

Visual Intelligence is the structured reasoning and orchestration layer above Reaper ImageForge. It turns an explicit creative brief into a deterministic prompt, a validated ImageForge request, an approval-bound work order, and a quality/revision plan.

It is Reaper source: reaper/generative/visual_intelligence.rpr. The language module owns policy and application logic. ImageForge remains the local inference runtime and loads operator-installed model weights.

## Capabilities

- Structured subject, action, environment, composition, camera, lighting, palette, materials, mood and render-intent briefs.
- Prompt compilation that keeps creative intent, camera direction, surface description and negative constraints distinct.
- Existing ImageForge tasks: text-to-image, image-to-image, inpainting, outpainting, ControlNet and diffusion upscaling.
- Approval-bound, idempotent generation actions with stable model, seed, prompt and task provenance.
- Quality gates for identity, palette, composition, prompt alignment, anatomy and visible artifacts.
- Bounded repair planning (maximum two iterations) and a structured human-review feedback event.

## Contract and execution

The module exports:

- visual_intelligence_contract()
- validate_visual_brief(brief)
- compile_visual_prompt(brief)
- build_visual_generation_plan(brief, approval_ref)
- evaluate_visual_quality(report)
- build_visual_repair_plan(asset_id, report, approval_ref)
- build_visual_feedback_event(...)

A plan is not an inference result. The generation action is submitted only by the permissioned local host adapter to ImageForge at 127.0.0.1:8765. The adapter must return the actual job and artifact metadata before the result can move to review. The generated image remains a candidate until a human approves it.

## Intelligence and learning boundary

The Reaper module provides deterministic semantic decomposition and policy checks; it does not claim that rules inside a Reaper source file constitute a neural network or a conscious computer mind. Neural inference comes from the selected, locally installed model. The quality report must be produced by a configured vision evaluator or a human reviewer; the numeric thresholds are policy gates, not a claim that Reaper itself has visual perception.

Feedback events create a typed curation record. They do not update model weights or train a LoRA automatically. Training requires a separate, explicit, consent-aware dataset preparation and training job, with its own validation and approval.

Model weights, datasets, LoRA files and generated media are external assets and must not be committed to this source repository.

## Validation

Run the Reaper source fixture with the installed runtime:

~~~sh
python -m reaper tests/visual_intelligence_contract.rpr
~~~

Real image generation additionally requires the ImageForge extras, a compatible local accelerator/runtime, an installed model that supports the requested task, and an approved host adapter.
