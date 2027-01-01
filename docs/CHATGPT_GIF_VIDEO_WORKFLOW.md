# Reaper — ChatGPT GIF and Video Workflow

## Purpose

This repository uses ChatGPT as a manual visual-generation partner for accurate product explainers, small animated demonstrations and reviewable motion assets. The repository does not assume a private ChatGPT API or store ChatGPT credentials. Use the profile at `config/chatgpt-motion-profile.v1.json` and the prompt pack at `prompts/CHATGPT_GIF_VIDEO_PROMPTS.md`.

## Workflow

1. Select one small, evidence-backed feature or scenario. Capture the real UI, source fragment, or approved reference asset first.
2. Copy the relevant prompt template into ChatGPT and attach only authorized reference files.
3. Ask for a short GIF loop for one interaction or a video for a multi-step explanation. Request stable typography, camera framing, palette and object identity.
4. Review the result against the repository constraints below. Correct invented details before publishing.
5. Store the prompt, source references, generated output and review note beside the project demo. Do not replace real test output or screenshots with AI-generated evidence.

## Repository-specific truth rules

- Spell the language name exactly Reaper.
- Show only syntax, commands, diagnostics and compiler stages grounded in current source or docs.
- Do not invent runtime behavior, performance numbers, supported targets or passing test results.

## Delivery targets

- **GIF:** small IDE, diagnostics and CLI workflow loops (3–7 seconds).
- **Video:** feature tours and source-to-artifact explainers (20–60 seconds).
- Prefer a stable 16:9 video frame; use 1:1 or 4:5 for compact loops where the UI remains legible.
- Keep labels readable and motion deliberate. Avoid rapid flashing, excessive camera movement and tiny UI text.
- Record the generation date, prompt version, source references and output hash when the asset becomes part of a release.

## Quality gate

Before accepting an asset, verify factual accuracy, typography, continuity, frame-to-frame stability, rights to reference materials and consistency with the current application. A visually polished clip is not evidence that the depicted feature exists. Use real captures for real product state; label illustrative scenes as illustrative.

## ChatGPT boundary

ChatGPT generation happens in the ChatGPT interface. This workflow prepares prompts and review rules; it does not automatically submit jobs, retrieve private generated files or bypass project-specific build/test workflows.
