# VentuSample Sovereign Beat 77 Policy

The **Sovereign Edition** is a mandatory per-request coverage contract for every
music-bearing VentuSample generation job and every sample pack that includes a
beat, loop, stem or musical one-shot.

## Ownership

- Reaper owns the canonical, versioned 77-item policy and fail-closed admission.
- VentuSample owns the request-specific plan, sound generation, sample buffers,
  offline DSP, quality gates and pack export.
- A user prompt may change the musical choices, but it cannot silently remove a
  feature from the 77-item accounting.
- Non-musical OS/application/game sound banks are not reclassified as beats.
  They can still carry the catalog as a scoped record, but beat coverage is
  required only when the pack includes musical content.

## The 77-point generation gate

The canonical ID/key/group/realization/evidence catalogue lives in
`ecosystem/ventusample/sovereign_beat_77_v1.rpr`. Every plan has exactly 77
ordered entries. Each entry must preserve the canonical ID and evidence route,
carry status `resolved`, and include a non-empty implementation receipt.
Missing, duplicated, reordered, unknown-version, unresolved or evidence-free
entries fail admission.

This prevents a prompt such as “make drums only” from causing the engine to
forget harmony, texture, processing, arrangement and mood: those dimensions
must still receive an explicit plan disposition (for example an intentionally
empty stem, an enabled/disabled processing decision, or an arrangement marker).
The plan is not allowed to silently omit them.

## Sample-pack mapping

For music-bearing packs the coverage block is written into
`creative_pack.json` alongside the actual exported files. It binds the
specification to the pack's `Music/`, `Stems/`, `OneShots/` and `SoundFX/`
assets, the selected seed, style, tempo, key/scale, bar count, sample rate,
groove and export quality settings. A feature may be represented by a renderer
lane, a DSP setting, an arrangement decision or a sample asset; the manifest
must say which. A source-dependent request (field recording, Foley or a real
vocal) must not be mislabeled as an authentic recording when only a procedural
substitute was rendered.

## Evidence and limitations

The 77-item admission test proves plan completeness and policy behavior. It
does not, by itself, prove that every listed DSP operator exists in every
renderer path or that a synthetic substitute is acoustically identical to a
real-world recording. Feature evidence is classified by realization route, and
audio quality remains subject to the VentuSample native quality gate and
human audition. Reaper does not inspect or transform audio.

## Conformance

The Reaper fixture `tests/ventusample_sovereign_beat_77_v1.rpr` tests full
coverage, duplicate and reordered IDs, missing entries, unresolved entries and
schema rejection. The workflow runs the fixture through both the reference
interpreter and the bytecode VM.
