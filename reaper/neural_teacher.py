"""Local curriculum planner and training supervisor for Reaper's neural stack.

The teacher only trains on explicit local datasets. It never downloads models,
collects files, opens network connections, or silently grants itself new data.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import random
from collections import Counter
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Sequence

from .neural import (
    JJUUy,
    SoniSpros,
    Tensor,
    Trainer,
    create_model,
    model_catalog,
    save_checkpoint,
)

DEFAULT_SEQUENCE_LENGTH = 1


@dataclass(frozen=True)
class TeachingPlan:
    model_name: str
    learning_mode: str
    task: str
    loss: str
    optimizer: str
    epochs: int
    batch_size: int
    learning_rate: float
    patience: int
    validation_rows: int
    seed: int
    notes: tuple[str, ...]

    def to_dict(self) -> dict[str, Any]:
        return {
            "model_name": self.model_name,
            "learning_mode": self.learning_mode,
            "task": self.task,
            "loss": self.loss,
            "optimizer": self.optimizer,
            "epochs": self.epochs,
            "batch_size": self.batch_size,
            "learning_rate": self.learning_rate,
            "patience": self.patience,
            "validation_rows": self.validation_rows,
            "seed": self.seed,
            "notes": list(self.notes),
        }


@dataclass
class TeachingResult:
    model_name: str
    model_id: str
    status: str
    plan: dict[str, Any]
    diagnostics: dict[str, Any]
    metric_name: str
    metric_before: float
    metric_after: float
    best_metric: float
    epochs_completed: int
    checkpoint_path: str | None
    dataset_fingerprint: str
    history: list[dict[str, float]]
    warnings: list[str]

    def to_dict(self) -> dict[str, Any]:
        return {
            "model_name": self.model_name,
            "model_id": self.model_id,
            "status": self.status,
            "plan": self.plan,
            "diagnostics": self.diagnostics,
            "metric_name": self.metric_name,
            "metric_before": self.metric_before,
            "metric_after": self.metric_after,
            "best_metric": self.best_metric,
            "epochs_completed": self.epochs_completed,
            "checkpoint_path": self.checkpoint_path,
            "dataset_fingerprint": self.dataset_fingerprint,
            "history": self.history,
            "warnings": self.warnings,
        }


class AutoTeacher:
    """Automatic, bounded training supervisor for all Reaper neural models."""

    def __init__(
        self,
        *,
        seed: int = 73,
        max_epochs: int = 120,
        batch_size: int = 16,
        patience: int = 12,
        validation_fraction: float = 0.2,
        checkpoint_dir: str | Path | None = None,
        max_samples: int = 100_000,
        max_features: int = 4_096,
        max_training_steps: int = 200_000,
        max_tensor_values: int = 1_000_000,
    ) -> None:
        if max_epochs < 1 or max_epochs > 5000 or batch_size < 1 or batch_size > 4096 or patience < 0:
            raise ValueError("training budgets must be positive and patience non-negative")
        if not 0.05 <= validation_fraction <= 0.5:
            raise ValueError("validation_fraction must be between 0.05 and 0.5")
        if max_samples < 2 or max_features < 1 or max_training_steps < 1 or max_tensor_values < 1:
            raise ValueError("dataset and training limits must be positive")
        self.seed = int(seed)
        self.max_epochs = int(max_epochs)
        self.batch_size = int(batch_size)
        self.patience = int(patience)
        self.validation_fraction = float(validation_fraction)
        self.checkpoint_dir = Path(checkpoint_dir) if checkpoint_dir is not None else None
        self.max_samples = int(max_samples)
        self.max_features = int(max_features)
        self.max_training_steps = int(max_training_steps)
        self.max_tensor_values = int(max_tensor_values)

    def diagnose(self, inputs: Any, targets: Any | None = None) -> dict[str, Any]:
        x = inputs if isinstance(inputs, Tensor) else Tensor(inputs)
        if x.shape[0] > self.max_samples or x.shape[1] > self.max_features:
            raise ValueError("dataset exceeds configured AutoTeacher safety limits")
        total_values = x.shape[0] * x.shape[1]
        columns = list(zip(*x.data))
        ranges = [max(col) - min(col) for col in columns]
        nonzero = [value for value in ranges if value > 0.0]
        scale_ratio = (max(nonzero) / min(nonzero)) if nonzero else 1.0
        report: dict[str, Any] = {
            "samples": x.shape[0],
            "features": x.shape[1],
            "constant_features": sum(value == 0.0 for value in ranges),
            "feature_ranges": ranges,
            "feature_scale_ratio": scale_ratio,
            "target_columns": None,
        }
        if targets is not None:
            y = targets if isinstance(targets, Tensor) else Tensor(targets)
            if y.shape[0] != x.shape[0]:
                raise ValueError("input and target row counts must match")
            if y.shape[1] > self.max_features:
                raise ValueError("target width exceeds configured AutoTeacher safety limits")
            total_values += y.shape[0] * y.shape[1]
            report["target_columns"] = y.shape[1]
            report["target_ranges"] = [
                max(col) - min(col) for col in zip(*y.data)
            ]
        if total_values > self.max_tensor_values:
            raise ValueError("dataset exceeds configured AutoTeacher tensor-value budget")
        return report

    @staticmethod
    def _fingerprint(inputs: Tensor, targets: Tensor | None) -> str:
        payload = {
            "inputs": inputs.to_list(),
            "targets": targets.to_list() if targets is not None else None,
        }
        encoded = json.dumps(
            payload, separators=(",", ":"), allow_nan=False
        ).encode("utf-8")
        return hashlib.sha256(encoded).hexdigest()

    def _split(
        self, inputs: Tensor, targets: Tensor | None, *, stratify: bool = False
    ) -> tuple[Tensor, Tensor | None, Tensor | None, Tensor | None, int]:
        count = inputs.shape[0]
        if count < 6:
            return inputs, targets, None, None, 0
        rng = random.Random(self.seed)
        if stratify and targets is not None:
            grouped: dict[int, list[int]] = {}
            for index, row in enumerate(targets.data):
                grouped.setdefault(int(row[0]), []).append(index)
            training_indices: list[int] = []
            validation_indices: list[int] = []
            for indices in grouped.values():
                rng.shuffle(indices)
                reserve = (
                    min(len(indices) - 1, max(1, round(len(indices) * self.validation_fraction)))
                    if len(indices) > 1 else 0
                )
                validation_indices.extend(indices[:reserve])
                training_indices.extend(indices[reserve:])
            if not validation_indices or len(training_indices) < 2:
                order = list(range(count))
                rng.shuffle(order)
                validation_count = max(1, min(count - 2, round(count * self.validation_fraction)))
                validation_indices, training_indices = order[:validation_count], order[validation_count:]
            rng.shuffle(training_indices)
            rng.shuffle(validation_indices)
        else:
            order = list(range(count))
            rng.shuffle(order)
            validation_count = max(1, min(count - 2, round(count * self.validation_fraction)))
            validation_indices = order[:validation_count]
            training_indices = order[validation_count:]
        train_x = inputs.rows(training_indices)
        validation_x = inputs.rows(validation_indices)
        train_y = targets.rows(training_indices) if targets is not None else None
        validation_y = targets.rows(validation_indices) if targets is not None else None
        return train_x, train_y, validation_x, validation_y, len(validation_indices)

    @staticmethod
    def _classification_labels(targets: Tensor) -> list[int]:
        if targets.shape[1] != 1:
            raise ValueError("cross-entropy requires one class-index column")
        labels: list[int] = []
        for row in targets.data:
            value = row[0]
            if not value.is_integer() or value < 0:
                raise ValueError("classification targets must be non-negative integer class IDs")
            labels.append(int(value))
        if len(set(labels)) < 2:
            raise ValueError("classification training requires at least two classes")
        return labels

    @staticmethod
    def _som_error(model: SoniSpros, inputs: Tensor) -> float:
        total = 0.0
        for sample in inputs.data:
            winner = model.winner(sample)
            total += sum(
                (value - prototype) ** 2
                for value, prototype in zip(sample, model.weights[winner])
            )
        return total / max(1, inputs.shape[0])

    def _make_plan(
        self,
        model: Any,
        name: str,
        task: str,
        samples: int,
        validation_rows: int,
        options: dict[str, Any],
    ) -> TeachingPlan:
        notes: list[str] = []
        effective_batch = min(self.batch_size, max(1, samples))
        if isinstance(model, SoniSpros):
            work_per_epoch = max(1, samples * model.units)
        else:
            work_per_epoch = max(1, math.ceil(samples / effective_batch))
            work_per_epoch *= max(1, len(getattr(model, "members", [])))
        planned_epochs = min(
            self.max_epochs, max(1, self.max_training_steps // work_per_epoch)
        )
        if planned_epochs < self.max_epochs:
            notes.append("Epoch count reduced to stay within the configured training-step budget.")
        if isinstance(model, SoniSpros):
            return TeachingPlan(
                name, "unsupervised", "clustering", "quantization_error",
                "competitive", planned_epochs, effective_batch, 0.35, 0,
                validation_rows, self.seed,
                tuple(notes + ["Soni Spros uses competitive learning; labels are not consumed."]),
            )
        if isinstance(model, JJUUy):
            return TeachingPlan(
                name, "self-supervised", "reconstruction", "mse", "adam",
                planned_epochs, effective_batch, 0.015,
                self.patience if validation_rows else 0, validation_rows,
                self.seed,
                tuple(notes + ["JJUUy reconstructs its input; no external labels are required."]),
            )
        selected_task = "classification" if task == "classification" else "regression"
        loss = "cross_entropy" if selected_task == "classification" else "mse"
        learning_rate = 0.01 if loss == "cross_entropy" else 0.02
        if samples < 16:
            learning_rate *= 0.75
            notes.append("Small dataset: reduced the initial learning rate.")
        if validation_rows == 0:
            notes.append("No held-out validation rows; early stopping is disabled.")
        return TeachingPlan(
            name, "supervised", selected_task, loss, "adam",
            planned_epochs, effective_batch, learning_rate,
            self.patience if validation_rows else 0, validation_rows,
            self.seed, tuple(notes),
        )

    def teach(
        self,
        model_name: str,
        inputs: Any,
        targets: Any | None = None,
        *,
        task: str = "regression",
        validation_data: tuple[Any, Any | None] | None = None,
        model_options: dict[str, Any] | None = None,
    ) -> TeachingResult:
        if task not in {"regression", "classification"}:
            raise ValueError("task must be explicitly 'regression' or 'classification'")
        x = inputs if isinstance(inputs, Tensor) else Tensor(inputs)
        y = targets if isinstance(targets, Tensor) else (Tensor(targets) if targets is not None else None)
        diagnostics = self.diagnose(x, y)
        fingerprint = self._fingerprint(x, y)
        options = dict(model_options or {})
        sequence_length = int(options.get("sequence_length", DEFAULT_SEQUENCE_LENGTH))
        if sequence_length < 1 or x.shape[1] % sequence_length:
            raise ValueError("feature width must be divisible by the recurrent sequence_length")
        is_recurrent = model_name.casefold().replace(" ", "-") in {"chinch-sopio-m", "chinch-sopio_m"}
        model_input_size = x.shape[1] // sequence_length if is_recurrent else x.shape[1]
        if is_recurrent:
            options.setdefault("sequence_length", sequence_length)
        for option_name in ("hidden_size", "latent_size", "units"):
            if option_name in options and (
                not isinstance(options[option_name], int)
                or options[option_name] < 1
                or options[option_name] > 256
            ):
                raise ValueError(f"{option_name} must be an integer between 1 and 256")
        if "members" in options and (
            not isinstance(options["members"], int)
            or options["members"] < 2
            or options["members"] > 8
        ):
            raise ValueError("members must be an integer between 2 and 8")
        options.setdefault("seed", self.seed)
        output_size = 1
        if y is not None:
            if task == "classification":
                labels = self._classification_labels(y)
                output_size = max(labels) + 1
                diagnostics["class_counts"] = {
                    str(label): count for label, count in sorted(Counter(labels).items())
                }
            else:
                output_size = y.shape[1]
        model = create_model(model_name, model_input_size, output_size, **options)
        warnings: list[str] = []
        if diagnostics["constant_features"]:
            warnings.append(
                f"{diagnostics['constant_features']} constant input feature(s) carry no training signal."
            )
        if diagnostics["feature_scale_ratio"] > 10_000:
            warnings.append(
                "Feature scales differ substantially; normalize features consistently before training."
            )
        if isinstance(model, SoniSpros):
            if y is not None:
                warnings.append("Targets were supplied but intentionally ignored by unsupervised Soni Spros.")
            train_x, _, validation_x, _, validation_rows = self._split(x, None)
            if validation_data is not None:
                validation_x = Tensor(validation_data[0])
                self.diagnose(validation_x)
                if validation_x.shape[1] != x.shape[1]:
                    raise ValueError("validation feature width must match training feature width")
                validation_rows = validation_x.shape[0]
            plan = self._make_plan(model, model_name, task, train_x.shape[0], validation_rows, options)
            before = self._som_error(model, validation_x if validation_x is not None else train_x)
            history = model.fit(
                train_x,
                epochs=plan.epochs,
                learning_rate=plan.learning_rate,
                seed=plan.seed,
            )
            evaluation = validation_x if validation_x is not None else train_x
            after = self._som_error(model, evaluation)
            best_metric = after
            metric_name = "quantization_error"
            epochs_completed = len(history)
            history_tail = history[-10:]
        else:
            if isinstance(model, JJUUy):
                if y is not None:
                    warnings.append("Targets were supplied but JJUUy uses input reconstruction targets instead.")
                effective_targets = None
            else:
                if y is None:
                    raise ValueError(f"{model.name} requires targets; use JJUUy or Soni Spros for label-free training")
                effective_targets = y
            train_x, train_y, validation_x, validation_y, validation_rows = self._split(
                x, effective_targets, stratify=(task == "classification" and not isinstance(model, JJUUy))
            )
            if validation_data is not None:
                validation_x = Tensor(validation_data[0])
                validation_y = (
                    Tensor(validation_data[1])
                    if validation_data[1] is not None
                    else (validation_x if isinstance(model, JJUUy) else None)
                )
                self.diagnose(validation_x, validation_y)
                validation_rows = validation_x.shape[0]
            if isinstance(model, JJUUy):
                train_y = None
                validation_y = validation_x if validation_x is not None else None
            if validation_x is not None and not isinstance(model, JJUUy) and validation_y is None:
                raise ValueError("supervised validation data must include targets")
            if validation_x is not None and validation_x.shape[1] != x.shape[1]:
                raise ValueError("validation feature width must match training feature width")
            if validation_x is not None and not isinstance(model, JJUUy) and validation_y.shape[0] != validation_x.shape[0]:
                raise ValueError("validation input and target row counts must match")
            plan = self._make_plan(model, model_name, task, train_x.shape[0], validation_rows, options)
            selected_loss = "mse" if isinstance(model, JJUUy) else plan.loss
            evaluation_before_x = validation_x if validation_x is not None else train_x
            evaluation_before_y = (
                evaluation_before_x if isinstance(model, JJUUy)
                else (validation_y if validation_x is not None else train_y)
            )
            before = Trainer._measure(
                model, evaluation_before_x, evaluation_before_y, selected_loss
            )
            validation_pair = (
                (validation_x, validation_y)
                if validation_x is not None and validation_y is not None
                else None
            )
            trained = Trainer(seed=plan.seed).fit(
                model,
                train_x,
                train_y,
                epochs=plan.epochs,
                batch_size=plan.batch_size,
                learning_rate=plan.learning_rate,
                optimizer=plan.optimizer,
                loss=selected_loss,
                patience=plan.patience,
                validation_data=validation_pair,
            )
            evaluation_x = validation_x if validation_x is not None else train_x
            evaluation_y = (
                evaluation_x if isinstance(model, JJUUy)
                else (validation_y if validation_x is not None else train_y)
            )
            after = Trainer._measure(model, evaluation_x, evaluation_y, selected_loss)
            best_metric = trained.best_loss
            metric_name = "validation_loss" if validation_x is not None else "training_loss"
            epochs_completed = trained.epochs_completed
            history_tail = trained.history[-10:]
        checkpoint_path: str | None = None
        if self.checkpoint_dir is not None:
            self.checkpoint_dir.mkdir(parents=True, exist_ok=True)
            destination = self.checkpoint_dir / f"{model.model_id}.checkpoint.json"
            save_checkpoint(
                model,
                destination,
                metadata={
                    "teacher": "Reaper AutoTeacher v1",
                    "model_name": model.name,
                    "dataset_fingerprint": fingerprint,
                    "plan": plan.to_dict(),
                    "metric_name": metric_name,
                    "metric_after": after,
                },
            )
            checkpoint_path = str(destination)
        return TeachingResult(
            model.name, model.model_id, "completed", plan.to_dict(), diagnostics,
            metric_name, before, after, best_metric, epochs_completed,
            checkpoint_path, fingerprint, history_tail, warnings,
        )

    def teach_stack(
        self,
        inputs: Any,
        targets: Any | None = None,
        *,
        task: str = "regression",
        model_options: dict[str, dict[str, Any]] | None = None,
    ) -> dict[str, Any]:
        """Train all eight models against the same explicit local dataset."""
        options_by_model = model_options or {}
        results: dict[str, Any] = {}
        for item in model_catalog():
            name = item["name"]
            result = self.teach(
                name,
                inputs,
                targets,
                task=task,
                model_options=options_by_model.get(name, options_by_model.get(item["id"], {})),
            )
            results[name] = result.to_dict()
        return {
            "status": "completed",
            "teacher": "Reaper AutoTeacher v1",
            "models_trained": len(results),
            "dataset_samples": len(inputs.data) if isinstance(inputs, Tensor) else len(inputs),
            "results": results,
        }


def run_self_test() -> dict[str, Any]:
    """Exercise the automatic teacher against all eight local model families."""
    inputs = [[float(index), float(index % 3)] for index in range(8)]
    targets = [[2.0 * row[0] - 0.5 * row[1]] for row in inputs]
    report = AutoTeacher(max_epochs=2, batch_size=4, patience=1).teach_stack(
        inputs, targets, task="regression"
    )
    if report["models_trained"] != 8:
        raise RuntimeError("AutoTeacher self-test did not cover all eight models")
    failed = [
        name for name, result in report["results"].items()
        if result["status"] != "completed"
        or not math.isfinite(result["metric_after"])
    ]
    if failed:
        raise RuntimeError("AutoTeacher self-test failed for: " + ", ".join(failed))
    return {
        "status": "passed",
        "teacher": "Reaper AutoTeacher v1",
        "models_trained": report["models_trained"],
        "model_metrics": {
            name: result["metric_after"]
            for name, result in report["results"].items()
        },
    }


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="reaper-neural-teacher",
        description="Train Reaper's local neural stack on an explicit JSON dataset.",
    )
    parser.add_argument("command", choices=("train", "self-test"), nargs="?", default="train")
    parser.add_argument("--data", default=None, help="local JSON file with inputs and optional targets")
    parser.add_argument("--model", default="all", help="model name or all (default: all)")
    parser.add_argument("--task", choices=("regression", "classification"), default="regression")
    parser.add_argument("--epochs", type=int, default=120)
    parser.add_argument("--batch-size", type=int, default=16)
    parser.add_argument("--patience", type=int, default=12)
    parser.add_argument("--seed", type=int, default=73)
    parser.add_argument("--checkpoint-dir", default=None)
    args = parser.parse_args(argv)
    if args.command == "self-test":
        try:
            print(json.dumps(run_self_test(), ensure_ascii=False, indent=2, allow_nan=False))
            return 0
        except Exception as error:
            parser.exit(1, f"reaper-neural-teacher self-test failed: {error}\\n")
    try:
        if args.data is None:
            raise ValueError("--data is required for the train command")
        data_path = Path(args.data)
        if data_path.stat().st_size > 16 * 1024 * 1024:
            raise ValueError("dataset JSON exceeds the 16 MiB CLI input limit")
        payload = json.loads(data_path.read_text(encoding="utf-8"))
        if not isinstance(payload, dict) or "inputs" not in payload:
            raise ValueError("dataset JSON must be an object with an 'inputs' array")
        teacher = AutoTeacher(
            seed=args.seed,
            max_epochs=args.epochs,
            batch_size=args.batch_size,
            patience=args.patience,
            checkpoint_dir=args.checkpoint_dir,
        )
        validation = payload.get("validation")
        if args.model.casefold() == "all":
            if validation is not None:
                raise ValueError("CLI stack mode currently uses deterministic automatic validation splits")
            report = teacher.teach_stack(payload["inputs"], payload.get("targets"), task=args.task)
        else:
            options = payload.get("model_options", {}).get(args.model, {})
            result = teacher.teach(
                args.model,
                payload["inputs"],
                payload.get("targets"),
                task=args.task,
                validation_data=(
                    (validation["inputs"], validation.get("targets"))
                    if validation is not None else None
                ),
                model_options=options,
            )
            report = result.to_dict()
        print(json.dumps(report, ensure_ascii=False, indent=2, allow_nan=False))
        return 0
    except (OSError, ValueError, TypeError, KeyError) as error:
        parser.exit(2, f"reaper-neural-teacher: {error}\n")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
