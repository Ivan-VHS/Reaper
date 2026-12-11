# Affect Layer v1

**Status:** specified cross-project contract. This document does not claim that parser, compiler, VM or runtime support has shipped.

Affect Layer separates message meaning from its chosen presentation. It gives applications a bounded, deterministic way to express user-selected preferences such as warmth, intensity, restraint and clarity without silently rewriting source facts or inferring a person's psychological state.

## Shared profile

The canonical interchange object is vhs.affect-profile.v1; its schema is schemas/affect-profile.v1.schema.json.

- profile_id is a stable ASCII identifier.
- warmth, intensity, restraint and clarity are subjective integer controls in the inclusive range 0–100.
- selection must be user_explicit. A profile is never selected by sentiment analysis, biometric data, passive observation or a model's guess about the user.
- semantic_lock and deterministic_preview are required to be true.
- A preview is reversible and must retain the source value alongside its presentation.

## Reaper language direction

The intended source-level direction is a typed profile declaration followed by an explicit presentation application. This is a design direction, not accepted grammar or evidence of compiler execution:

    type AffectProfile = {
        warmth: UnitInterval,
        intensity: UnitInterval,
        restraint: UnitInterval,
        clarity: UnitInterval
    }

    affect_profile "calm_focus" {
        warmth = 0.72;
        intensity = 0.36;
        restraint = 0.80;
        clarity = 0.94;
    }

    message "Build completed." with affect calm_focus;

A language implementation must separately add parser/AST/IR support, diagnostics, source maps, runtime semantics and conformance fixtures before claiming executable support.

## Invariants

1. **Meaning is immutable by default.** The adapter may alter tone, layout, emphasis, pacing or sound-design metadata; it must not alter numeric evidence, decision outcomes, user-authored facts or domain state.
2. **Explicit selection only.** No emotion recognition, psychological diagnosis, personality inference or hidden personalization.
3. **Deterministic preview.** Identical source, profile and adapter version produce identical output.
4. **Visible uncertainty.** Unknown, partial and candidate evidence cannot be styled into certainty or omitted to make a result more persuasive.
5. **Accessibility wins.** Reduced-motion and high-contrast preferences override decorative profile settings.
6. **Domain ownership stays local.** Reaper owns the shared language/policy contract; each application repository owns its adapter and domain semantics.

## Repository adapters

| Repository | Allowed presentation domain | Protected invariant |
|---|---|---|
| DAK | User-session shell warmth, density, motion and contrast | No kernel, security, privilege or session-state changes |
| Pytyliki | Diagnostic verbosity, evidence detail and emphasis | Processor, benchmark and telemetry values remain unchanged |
| OPlague | Inspection explanation and provenance visibility | Verdict, uncertainty and read-only inspection boundary remain unchanged |
| VentuSample | User-selected sound-design profile for offline preview/render | No DSP in real-time callbacks; render requires normal approval |
| Kaskad | Subjective colour-palette coordinates | Aesthetic heuristics never become mathematical proof |
| Ynifed | Explicitly authored context on a decision record | No automatic emotion inference or decision-lifecycle changes |
| MEMENTO | Notification presentation preferences | Priority, due time, lifecycle and persistence remain unchanged |
| SAM | Calm/concise wording of merge-status messages | Eligibility, approvals, CI gates and merge actions remain unchanged |

## Versioning and maturity

The v1 schema is an interchange contract only. Local .rpr adapters may validate and project the profile, but their presence does not establish a cross-repository runtime, a trained affect model, or automatic state recognition. Any future syntax or wire-format change must be versioned and accompanied by positive, negative, boundary and deterministic-replay tests.
