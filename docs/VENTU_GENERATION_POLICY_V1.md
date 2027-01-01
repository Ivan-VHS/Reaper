# Reaper × VentuSample Generation Policy v1

This module owns the cross-project decision layer for measured VentuSample
render metadata. It uses Reaper's bounded `ai_primitives.rpr` numerical
functions (`sigmoid` and `softmax`) to normalize and rank clipping,
true-peak and stereo/mono-compatibility risks.

It is deliberately not a neural model, a music generator, an audio processor
or a mastering limiter. The output is an advisory gate only:

1. Clipped output is blocked from loudness promotion.
2. True-peak overs require a true-peak-aware mastering/export stage.
3. Poor mono fold-down or strongly adverse stereo correlation requires review.
4. Passing these gates means only `READY_FOR_HUMAN_REVIEW`, not certified
   mastering quality.

The module accepts integer measurements in parts per million and milli-units
so serialized evidence can be validated without floating-point parsing
ambiguity. It has no file, network, device, model-download or implicit FFI
effects.
