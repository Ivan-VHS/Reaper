# Reaper audio-domain ownership boundary

Reaper is the general-purpose language, compiler, runtime and tooling project. It no longer ships its own native C17 music-genre frontend, audio-loudness report consumer, or duplicate VentuSample pack auditor.

Ownership after consolidation:

- VentuSample owns offline audio generation, DSP, loudness analysis, pack manifests, genre profiles, and the retained Reaper-language loudness compatibility adapter under integrations/reaper/compat/.
- Reaper owns language syntax/runtime and the generic ability to execute .rpr contracts. The GENREFLOW directory is retained as a language-domain fixture and MIDI interoperability example, not as an audio renderer or DSP backend.
- Pytyliki owns bounded processor/system discovery and generic metrics. Its old audio-analysis implementation is no longer a capability of Pytyliki or a dependency of Reaper.

Removed from Reaper: src/music_genre.c, include/reaper/music_genre.h, its native test and schema, the reaper/ventusample.py duplicate pack auditor, the duplicate pack schema/test, and the loudness policy copy. The Reaper-specific loudness adapter and historical report schema are retained by VentuSample as integration compatibility assets.

The general-purpose Reaper runtime remains free of a global audio callback, sample renderer, plugin host, or audio device subsystem. The standalone HopeYouRise/HYR game runtime is the explicit bounded exception: it owns game-specific PCM mixing and DSP in user space. DAK owns the PCM endpoint; VentuSample continues to own offline generation, mastering and asset preparation.
