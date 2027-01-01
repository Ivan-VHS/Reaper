# Reaper: generative media contracts

A typed workflow layer for better images, GIFs, video and music. Reaper owns the semantic contract and validation; provider adapters own model-specific network calls and local renderers.

## Prompt and quality tools

```bash
python media_generation/prompt_builder.py --modality image --brief "Describe the asset"
python media_generation/prompt_builder.py --modality gif --brief "Describe the motion" --motion "Stable subject identity and seamless return"
python media_generation/prompt_builder.py --modality video --brief "Describe the shot sequence"
python media_generation/prompt_builder.py --modality audio --brief "Describe the sound or instrumental cue"
python media_generation/quality_gate.py
python -m unittest discover -s tests -p 'test_media_generation*.py' -v
```

## Integration contract

- The profile is the modality capability and acceptance source of truth.
- Prompt generation is deterministic and local; it does not call a model.
- A future or external provider must implement an explicit versioned adapter and return provenance.
- The quality gate verifies manifest integrity, safe paths and available media metadata; subjective review remains mandatory.

## Current provider boundaries (2027-01-01)

GPT Image 2.6 supports still-image and animated-GIF generation. Sora Web/App and API were discontinued in 2026, so video requires another configured provider. ChatGPT Work sound generation is interactive, not an API; supported sound outputs include instrumentals, effects, ambience and speech.

Keep Reaper provider-neutral: do not place retired endpoint assumptions in the semantic core or claim an adapter exists before it is configured and tested.
