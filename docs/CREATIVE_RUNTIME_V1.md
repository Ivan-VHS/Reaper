# Reaper Creative Runtime v1

## Purpose

This slice connects the existing graphics, game, sound and evolution contracts without collapsing their ownership boundaries. Reaper owns project semantics, deterministic admission, versioned contracts and orchestration. The C17 vector canvas provides bounded vector-to-SVG output; the C17 creative bridge provides synchronous, capability-checked module messages.

## Graphics and appearance

The files \`include/reaper/vector_canvas.h\` and \`src/vector_canvas.c\` implement a bounded vector scene with cubic and quadratic Bézier paths, linear/radial gradients, affine transforms, opacity, z-order and deterministic SVG serialization. It is a real CPU SVG renderer for the supported vector subset. It is not a GPU renderer and does not provide browser text shaping, native window hosting, shader compilation or ray tracing.

\`frameworks/creative_runtime.rpr\` declares feature requirements for larger scenes. A project can request advanced clipping, masks, shaped text, HDR, GPU compute, ray tracing, procedural materials and post-processing, but those features are admitted only when a host explicitly advertises them.

The existing \`ui_runtime\` scene/layout/renderer callback ABI is integrated into CMake in this task. Its current primitive set remains the stable portable UI substrate.

## Games

Reaper validates Game Forge dependencies and fixed-step limits, then exposes a creative facade over the existing game modules for fixed-point 2D physics, GPU command/resource submissions, device audio stream admission, focused input, network packets/replay, HMAC request envelopes, durable snapshots and game-engine command batches. This is still a policy and dispatch boundary: actual device/OS work requires qualified host adapters. The 2D solver does not imply a complete 3D game engine or universal physics coverage.

## Audio processing and editing

Reaper imports the canonical `ecosystem/ventusample.rpr` peer contract and `ecosystem/ventusample/audio.rpr` offline request contract. It reuses their validators for creative sessions, musical timebases, pack manifests, chop plans, analysis records, offline render requests, routes and buffer sizing. The peer exposes 86 versioned domain records, including offline chains, processing budgets, render receipts, offline jobs and production reports. Reaper does not duplicate the audio editing or DSP subsystem: VentuSample remains the owner of the actual project/session editing, creative DSP, sample rendering, slicing, resampling and offline processing. Device-level game SFX remains separately covered by the existing game-audio policy.

## Interoperability

\`creative_bridge\` registers modules with ABI versions and explicit capability masks. A message is accepted only when the source provides and target accepts the same single capability bit. Payloads are copied into bounded storage; sequences are monotonic per source. A too-small receive buffer leaves the message queued.

The bridge is synchronous and host-serialized. It does not load plugins, create threads, call foreign code or grant OS/device privileges.

## Self-improvement

Creative Runtime is connected to the existing Reaper-native IVHS evidence and improvement ledgers in `selfhost/ivhs_evolution_core.rpr`. It uses the existing append-only evidence records, proposal dependencies and legal status transitions (`IDENTIFIED → SPECIFIED → IMPLEMENTED → TESTED → VERIFIED`, with rejection/rollback paths).

The existing `reaper/self_improvement.py` host loop proposes a candidate diff through a caller-supplied provider, tests it in a disposable Git worktree, rejects out-of-scope/unsafe edits, and returns passing diffs for independent human review. It does not supply a model/provider itself, self-approve changes, commit/push, or merge. Creative Runtime adds a measurable evidence gate; missing negative/fuzz/differential/compatibility/security/rollback evidence blocks promotion. Native compiler and host-adapter claims still require their own CI and platform evidence.

## Verification targets

- \`native-vector-canvas\`
- \`native-creative-bridge\`
- \`native-ui-runtime\`
- \`python-creative-runtime\`
- \`python-graphics-minimums\`
- \`native-tensor-compute\`

Native GPU/device backends and VentuSample DSP remain separate integration targets and must be tested on their actual host/toolchain.
