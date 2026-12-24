# Reaper AutoTeacher v1

**Status: Partial — executable Python reference supervisor for all eight v1 models.**

AutoTeacher is the local training supervisor for the Reaper neural stack. It sits above reaper.neural and uses the existing tensor, model, loss, optimizer and checkpoint implementations; it does not create a parallel neural runtime.

## What the teacher automates

1. **Dataset preflight.** Checks tensor shape and finite values through the existing Tensor constructor, verifies input/target row counts, enforces configurable sample/feature limits, identifies constant features and reports feature-scale imbalance.
2. **Learning-mode selection.** Uses supervised training for Balam, Chinch Sopio-M, Bell AMI, U men YART, Pbravanchio and EVANJELLY; self-supervised reconstruction for JJUUy; and unsupervised competitive learning for Soni Spros.
3. **Task/loss selection.** Regression uses MSE. Classification must be explicitly requested and uses integer class IDs with cross-entropy. The teacher does not guess whether integer-valued targets mean classes or regression values.
4. **Training plan.** Chooses bounded epoch/batch budgets, Adam for gradient-trained models, a conservative starting learning rate, and validation-based patience. Soni Spros receives its own competitive-learning schedule.
5. **Evaluation.** Uses a deterministic local holdout split when at least six rows are available. Smaller datasets are trained without automatic early stopping; an explicit validation set can be supplied to the Python API.
6. **Checkpointing.** When a checkpoint directory is explicitly provided, writes an atomic JSON checkpoint for each trained model. Metadata contains a dataset SHA-256 fingerprint, training plan and metrics, not the raw dataset.

## Stack coverage

| Model | Teacher-selected mode | Evaluation |
|---|---|---|
| Balam | Supervised | MSE or cross-entropy |
| Chinch Sopio-M | Supervised sequence prediction | MSE or cross-entropy |
| JJUUy | Self-supervised input reconstruction | Reconstruction MSE |
| Bell AMI | Supervised | MSE or cross-entropy |
| U men YART | Supervised | MSE or cross-entropy |
| Soni Spros | Unsupervised competitive learning | Quantization error |
| Pbravanchio | Supervised | MSE or cross-entropy |
| EVANJELLY | Supervised ensemble training | MSE or cross-entropy |

## Python API

    from reaper.neural_teacher import AutoTeacher

    features = [[float(i), float(i % 3)] for i in range(30)]
    targets = [[2.0 * row[0] - 0.5 * row[1]] for row in features]

    teacher = AutoTeacher(
        seed=73,
        max_epochs=120,
        batch_size=16,
        patience=12,
        checkpoint_dir="models/learned",
    )

    # Trains all eight model families.
    report = teacher.teach_stack(features, targets, task="regression")
    print(report["models_trained"])

For a classification task, pass task="classification" and a one-column target containing non-negative integer class IDs. The output dimension is inferred from the largest class ID.

For a temporal Chinch Sopio-M model, provide flattened fixed-length windows and set its per-model options:

    result = teacher.teach(
        "Chinch Sopio-M",
        flattened_windows,
        targets,
        model_options={"sequence_length": 4, "hidden_size": 24},
    )

## CLI

The CLI reads only an explicitly named local JSON dataset. Example:

    {
      "inputs": [[0.0, 0.0], [1.0, 0.0], [0.0, 1.0], [1.0, 1.0]],
      "targets": [[0.0], [1.0], [1.0], [2.0]]
    }

    reaper-neural-teacher train --data dataset.json --model all --task regression --checkpoint-dir models/learned
    reaper-neural-teacher train --data classes.json --model Balam --task classification
    reaper-neural-teacher self-test

model=all trains every model family on the same explicit local data. The teacher supplies input reconstruction targets to JJUUy and does not pass target labels into Soni Spros. The command line uses deterministic automatic holdout for stack mode. For a single model, a JSON validation object with inputs and (for supervised models) targets can be supplied.

## Guardrails

- No network calls, hosted AI, model downloads, third-party numerical dependencies or background data collection.
- No silent file discovery: the caller explicitly supplies the dataset.
- No automatic class/regression guessing; classification is opt-in.
- Training has configurable sample/feature/tensor-value limits, an epoch ceiling and a training-step budget.
- Dataset contents are not written to checkpoint metadata; only a SHA-256 fingerprint is stored.
- A checkpoint is created only when checkpoint_dir is explicitly configured.
- The teacher creates and trains fresh model instances. It does not resume optimizer state or mutate unrelated project models.

## Verification

    python -m unittest discover -s tests -p "test_neural_teacher.py" -v
    python -m reaper.neural_teacher self-test

These tests qualify the Python CPU reference supervisor. They do not qualify GPU, native C17, Reaper VM, Reaper source syntax, Studio UI or distributed-training parity. Those remain separate implementation and acceptance gates.
