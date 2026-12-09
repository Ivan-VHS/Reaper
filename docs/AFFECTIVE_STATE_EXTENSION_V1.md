# AFFECT — expressive-state language extension v1

**Version:** 1.0.0  
**Source module:** \`frameworks/affect/core.rpr\`  
**Executable example:** \`examples/affect.rpr\`  
**Maturity:** Partial — executable Reaper-source module on the reference runtime; native C17 and VM parity are not claimed.

## Purpose and boundary

AFFECT provides one deterministic language-level model for declared expressive states, state modifiers, regulation, sensitivity tuning, transitions, stimulus response and derived expression profiles.

The model is intended for explicitly supplied application, dialogue, narrative, character, interface or content-generation parameters. It does not observe a person, infer a person's actual feelings, diagnose a psychological condition or claim that numerical values measure a universal human emotional state. A caller supplies the values and chooses how to use the resulting profile.

AFFECT is implemented as an importable Reaper source module. It does not add reserved words or a second parser grammar. Programs use the existing module and function-call syntax, including the canonical \`::\` flow operator where useful. This keeps the extension executable on the current grammar instead of advertising syntax that the parser does not implement.

## State model

A state is the seven-field list:

\`\`\`text
[
  "reaper.affect.state.v1",
  label,
  valence,       # [-1, 1]
  arousal,       # [0, 1]
  dominance,     # [-1, 1]
  intensity,     # [0, 1]
  sensitivity    # [0, 1]
]
\`\`\`

All numeric fields must be finite numbers; booleans, NaN and out-of-range values are rejected. Labels are non-empty text. The state is immutable by convention: every operation returns a new validated state rather than modifying the input list.

A modifier is:

\`\`\`text
[
  "reaper.affect.modifier.v1",
  label,
  valence_delta,       # [-2, 2]
  arousal_delta,       # [-1, 1]
  dominance_delta,     # [-2, 2]
  intensity_delta,     # [-1, 1]
  sensitivity_delta    # [-1, 1]
]
\`\`\`

A stimulus is the explicit three-field tuple \`[valence_delta, arousal_delta, salience]\`. It is input data, not an inferred emotional reaction.

Every public operation returning a result uses one envelope:

- Success: \`["ok", payload]\`
- Failure: \`["err", ["reaper.affect.diagnostic.v1", code, message]]\`

## Public API

| Export | Contract |
|---|---|
| \`state(label, valence, arousal, dominance, intensity, sensitivity)\` | Constructs and validates a state. |
| \`validate_state(value)\` | Validates the state schema, label and all coordinate bounds. |
| \`modifier(label, dv, da, dd, di, ds)\` | Constructs a bounded modifier. |
| \`validate_modifier(value)\` | Validates a modifier record and its allowed delta ranges. |
| \`apply_modifier(state, modifier, strength)\` | Applies a modifier at strength \`[0, 1]\`; each output coordinate is clamped to its state range. |
| \`regulate(state, target_arousal, target_intensity, strength)\` | Moves arousal and intensity toward explicit targets by linear interpolation. |
| \`tune_sensitivity(state, target, strength)\` | Moves sensitivity toward an explicit target. |
| \`transition(from, to, progress)\` | Interpolates all five coordinates between validated states. |
| \`blend_states(left, right, ratio)\` | Equivalent state blend using the same transition semantics. |
| \`validate_stimulus(stimulus)\` | Validates caller-supplied valence/arousal deltas and salience. |
| \`respond(state, stimulus)\` | Applies bounded deltas scaled by state sensitivity and stimulus salience. |
| \`classify_tone(state)\` | Returns a deterministic descriptive tone label. |
| \`expression_profile(state)\` | Returns tone, pace, emphasis, stance, warmth and attention metadata. |
| \`compare_states(left, right)\` | Returns per-coordinate deltas and normalized mean distance. |

## Transformation semantics

For modifier strength \(s\), each output coordinate is computed as:

\`\`\`text
x' = clamp(x + delta * s)
\`\`\`

The target range is \([-1, 1]\) for valence and dominance, and \([0, 1]\) for arousal, intensity and sensitivity. Regulation and sensitivity tuning use linear interpolation:

\`\`\`text
x' = x + (target - x) * strength
\`\`\`

The response adapter uses the declared sensitivity and stimulus salience:

\`\`\`text
gain = sensitivity * salience
valence' = clamp(valence + stimulus.valence_delta * gain * 0.25)
arousal' = clamp(arousal + stimulus.arousal_delta * gain * 0.35)
intensity' = clamp(intensity + salience * gain * 0.25)
\`\`\`

The coefficients are transparent deterministic defaults, not empirically validated psychological constants. Applications that need different behavior should supply their own versioned modifier profile.

## Descriptive tone and expression mapping

Tone classification is a fixed rule table over valence and arousal:

| Condition | Tone |
|---|---|
| valence ≥ 0.35 and arousal ≥ 0.65 | \`uplifted\` |
| valence ≥ 0.35 and arousal < 0.65 | \`warm\` |
| valence ≤ -0.35 and arousal ≥ 0.65 | \`tense\` |
| valence ≤ -0.35 and arousal < 0.65 | \`somber\` |
| otherwise arousal ≥ 0.70 | \`alert\` |
| otherwise arousal ≤ 0.25 | \`calm\` |
| all remaining states | \`balanced\` |

The expression profile independently maps arousal to pace, intensity to emphasis, dominance to stance, valence to warmth and sensitivity to attention. It returns metadata only; it does not synthesize text, audio, facial animation or behavior by itself.

## Diagnostics

Stable codes currently emitted by the module:

- \`AFF-E001\`–\`AFF-E009\`: malformed or out-of-range state.
- \`AFF-E020\`–\`AFF-E028\`: malformed or out-of-range modifier.
- \`AFF-E030\`: invalid modifier strength.
- \`AFF-E040\`–\`AFF-E042\`: invalid regulation target or strength.
- \`AFF-E050\`–\`AFF-E051\`: invalid sensitivity target or strength.
- \`AFF-E060\`: invalid transition progress.
- \`AFF-E070\`–\`AFF-E074\`: malformed or out-of-range stimulus.

Validation fails closed. No operation silently accepts a malformed record. Modifier application deliberately clamps its computed output because saturation is part of that operation's documented contract.

## Run and test

From the repository root:

\`\`\`sh
python -m reaper --check examples/affect.rpr
python -m reaper examples/affect.rpr
python -m unittest discover -s tests -p "test_affect.py" -v
\`\`\`

The acceptance example covers construction, schema validation, modifier application, regulation, sensitivity tuning, interpolation/blending parity, explicit stimulus response, tone classification, expression metadata, state comparison, boundary clamping and negative inputs. Its expected final output is:

\`\`\`text
AFFECT_OK
\`\`\`

## Implementation limits

- This increment is a Reaper-source standard-library module executed by the Python reference runtime.
- The module is not yet a native C17 intrinsic, native-AOT lowering or verified VM implementation.
- No new lexer token, parser production, built-in type constructor or cross-backend ABI is claimed.
- The data records are versioned list contracts because the current executable language surface does not provide a shared native record/enum type for this module.
- A passing reference-runtime example does not establish psychological validity, user-state inference or cross-backend parity.
