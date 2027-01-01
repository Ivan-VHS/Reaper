# Audio-domain ownership boundary

VentuSample is the only repository-level owner of audio production and audio runtime modules across this portfolio.

## Ownership

- **VentuSample** owns sample generation, recording/import, DSP authoring, editing, mixing, mastering, playback/audition, loudness analysis, routing, audio plug-ins, pack manifests and rendered audio exports.
- **HopeYouRise / HYR** owns deterministic game simulation, collision, presentation, scene transforms and content metadata. It does not ship a mixer, player, DSP chain, audio callback, audio-device adapter or game audio-policy module.
- **Reaper** owns language syntax/runtime and non-audio application policy. It does not become a DAW, audio renderer, device host, codec decoder or playback subsystem.
- **Duck and other platform services** may expose ordinary system media capabilities to applications, but no second application-level audio engine is introduced in Reaper or HopeYouRise.

## Integration boundary

VentuSample exports authored media and a versioned content manifest. Other products may store those outputs as opaque assets and refer to them by stable identifiers. They must not duplicate VentuSample's DSP, mixing, mastering, sample playback or project-editing modules. Any platform playback requirement remains an explicit host/platform integration decision and is not implemented as a second repository-owned audio subsystem.

## Verification

Repository CI must reject newly introduced audio engine targets, audio-device callbacks and embedded DSP modules outside VentuSample. Product-specific non-audio test suites must remain buildable without audio SDKs or audio runtimes.
