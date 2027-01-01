# RVoid Learning Governance v1

**Status:** executable Reaper admission and evaluation policy; no trainer or model runtime is shipped  
**Language:** Reaper (`.rpr`)  
**Native primitive:** portable C17 Q16.16 arithmetic  
**Source:** `domains/rvoid/stdlib/rvoid_learning.rpr`  
**Fixture:** `domains/rvoid/examples/rvoid_learning.rpr`

## Purpose

RVoid Learning Governance v1 makes training inputs and candidate promotion reviewable before a future host training engine is allowed to consume them. Reaper owns the source-level policy: dataset identity, sample provenance, split separation, label state, consent flags, bounded training settings and evaluation admission. The host remains responsible for verifying actual content hashes, signatures, rights, storage, isolation, training and artifact I/O.

This milestone deliberately does **not** implement tensor allocation, tokenization, forward/backward passes, optimizer execution, checkpoint loading, model-weight writes, online learning or live inference. A contract fixture is not a trained model.

## Data contracts

### Training sample

`rvoid.training-sample.v1` records opaque input/target handles, source kind, provenance, input and target SHA-256 values, consent plus a consent-evidence reference, redaction plus a redaction-evidence reference, human-review state plus a review-evidence reference, label state, split, sample weight and creation time.

- `user_feedback` is rejected without explicit consent and a non-empty consent-evidence reference.
- Every source must carry a redaction declaration and a non-empty redaction-evidence reference before it can enter a learning dataset.
- Any sample marked human-reviewed must carry a review-evidence reference; `synthetic_verified` is rejected unless it has been human-reviewed and has that reference. Synthetic samples are disabled by default in **all** splits, not only the optimizer's training partition.
- The references are opaque host handles, not proof by themselves. The trusted host must resolve and authenticate the consent, redaction and review records before admission.
- Labels in the train and validation partitions must be `approved` before admission.
- The host must verify the digest against the bytes it reads. Reaper validates the declared digest shape only; a 64-character string is not cryptographic evidence.
- The contract stores opaque handles, not raw prompts, targets, personal data, API keys or media bytes.

### Dataset and split isolation

`rvoid.training-dataset.v1` requires a bounded set of samples, unique sample IDs and unique input digests, plus non-empty train, validation and test partitions. Identical input content cannot be repeated or moved across splits under different sample IDs. The `test` partition is counted separately, is never included in the optimizer admission count and is returned as `test_split_sealed`.

The host must make split assignment reproducible and preserve it in the signed dataset manifest. Reaper cannot prove that a host has not leaked test data into a tokenizer, prompt, retrieval index, pretraining run or human tuning workflow; that is a host data-lineage and audit obligation.

### Training policy

The policy bounds epochs, batch size, Q16.16 learning-rate and gradient-clip values, training sample count and early-stop parameters. It requires human review. Synthetic samples are disabled by default and require a deliberate policy opt-in after they have been independently verified and reviewed.

The numeric limits are admission bounds, not universal recommendations for a model, dataset or optimizer. A future trainer must separately validate optimizer-specific semantics, numerical stability and hardware/resource budgets.

### Candidate evaluation

A candidate is only marked `candidate_ready` when:

1. the evaluation references the exact admitted dataset digest;
2. it covers the complete validation partition;
3. its artifact differs from the baseline;
4. validation loss improves by at least the policy threshold;
5. validation accuracy does not regress;
6. the safety regression count is zero; and
7. an authorized human explicitly approves the candidate and supplies a non-empty approval-evidence reference.

The evaluation record contains separate sample counts, loss and accuracy for the complete validation and sealed test partitions. The candidate must improve validation loss by the configured threshold, preserve validation accuracy, and not regress either test loss or test accuracy. The test partition must be complete and must never be fed to optimizer batches. The result carries the approval-evidence and candidate-artifact references, and explicitly requires an atomic backup, canary and rollback path. It does not update active weights. The boolean approval field without a reference is rejected. The trusted host must authenticate the approval record and verify that the approver is authorized for this model and release. Before any future promotion, a trusted host must also verify that the report's baseline digest is the currently active artifact, verify candidate and tokenizer hashes/signatures, confirm model/data/license provenance, run independent safety and quality suites, back up the active artifact, canary the candidate, monitor it and retain immediate rollback.

## C17 Q16.16 arithmetic

`include/reaper/rvoid_fixed.h` exposes bounded signed Q16.16 operations implemented in `src/rvoid_fixed.c` without compiler-specific 128-bit integer extensions. The API provides checked addition, subtraction, multiplication, division, rational conversion and square root.

- Inputs and outputs are signed raw Q16.16 integers; one is `65536`.
- Fractional raw units are truncated toward zero.
- Division by zero, negative square-root input, invalid output pointers and overflow return explicit status values.
- An output argument is left unchanged when an operation fails.
- The routines do not implement sigmoid, exponential, logarithm, softmax, loss functions, automatic differentiation or an optimizer.

Q16.16 has a finite dynamic range and limited fractional resolution. It is not a drop-in replacement for F32/F16/BF16 Transformer kernels. A future numerical implementation must specify accumulation precision, saturation/overflow rules, approximation error, gradient behavior and conformance vectors before it is used for training.

## Why the supplied prototype is not executed

The supplied pseudocode is useful as a feature sketch, but its numerical and training path is not safe to promote as-is:

| Prototype behavior | Problem | Required direction |
|---|---|---|
| Linear clamp called sigmoid | It is not the sigmoid function | Implement a defined approximation/table and prove its error bounds |
| `1 + x` used as exponential in softmax | It can produce zero denominators and is not a stable softmax | Use a stable, bounded exponential/log implementation with adversarial tests |
| Division by zero returns zero | Hides invalid model math | Return a typed error and leave outputs unchanged |
| Loss uses `1 - p` as cross entropy | It is not `-log(p)` and changes the optimization objective | Define a numerically stable log-softmax/cross-entropy contract |
| Only two weight matrices get numerical gradients | Most of the model cannot learn; finite differences are prohibitively expensive | Implement analytic/autodiff gradients with complete tensor coverage and gradient checks |
| Adam state resets each epoch | Optimizer history is lost | Persist and checkpoint optimizer state with the training run |
| Validation takes the first records | Split is order-dependent and can leak | Use stable, seeded, provenance-preserving train/validation/test manifests |
| Generic synthetic targets are automatically trained | Generated text is not ground truth | Quarantine generated samples until provenance and human review are complete |
| Candidate weights are always blended into active weights | A worse model can silently replace a good one | Use evaluation-gated candidate artifacts, canary and rollback; no automatic promotion |

## Verification

From the repository root:

```sh
python -m reaper --check domains/rvoid/examples/rvoid_learning.rpr
python -m reaper domains/rvoid/examples/rvoid_learning.rpr
python -m reaper --engine vm domains/rvoid/examples/rvoid_learning.rpr
```

Expected marker: `REAPER_RVOID_LEARNING:PASS`.

The C arithmetic leaf is also part of the CMake/CTest suite as `native-rvoid-q16-fixed-arithmetic`. A passing policy fixture proves contract behavior on the Reaper execution engine; it does not prove training, tensor kernels, model quality, artifact authenticity or inference.

## Next implementation gates

1. Version and verify the host-side dataset manifest and split generator; add deterministic leakage and provenance tests.
2. Define a trusted artifact-store/loader ABI with digest, signature, tokenizer and baseline binding verification.
3. Specify tokenizer behavior and golden tokenization vectors before training data is materialized.
4. Define a tensor layout, dtype/accumulation contract and independently tested C/Pytyliki kernels.
5. Add analytic/autodiff gradient primitives with finite-difference cross-checks on tiny networks.
6. Implement stable normalization, softmax/log-softmax and cross-entropy with numeric error budgets.
7. Implement checkpointed optimizer state and deterministic resume/replay.
8. Add run isolation, resource quotas, cancellation and audit events to the host trainer.
9. Establish baseline/candidate evaluation suites across quality, safety, multilingual and coding workloads.
10. Qualify signed candidate packaging, canary, rollback and operator-controlled promotion.
