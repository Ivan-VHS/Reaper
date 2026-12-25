"""First-party, offline neural learning engine for Reaper.

The reference backend is pure Python and CPU-only. It has no network access,
no model downloads, and no third-party numerical dependencies.
"""
from __future__ import annotations

import argparse
import json
import math
import os
import random
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Iterable, Sequence

SCHEMA_VERSION = 1


def _matrix(value: Any) -> list[list[float]]:
    if isinstance(value, Tensor):
        return [row[:] for row in value.data]
    if isinstance(value, (int, float)) and not isinstance(value, bool):
        return [[float(value)]]
    if not isinstance(value, (list, tuple)) or not value:
        raise ValueError("tensor data must be a non-empty scalar, vector, or matrix")
    if isinstance(value[0], (list, tuple)):
        rows = [[float(item) for item in row] for row in value]
    else:
        rows = [[float(item) for item in value]]
    width = len(rows[0])
    if width == 0 or any(len(row) != width for row in rows):
        raise ValueError("tensor rows must have one consistent, non-zero width")
    if not all(math.isfinite(item) for row in rows for item in row):
        raise ValueError("tensor values must be finite")
    return rows


def _shape(data: list[list[float]]) -> tuple[int, int]:
    return len(data), len(data[0])


def _broadcast_shape(a: tuple[int, int], b: tuple[int, int]) -> tuple[int, int]:
    dims = []
    for left, right in zip(a, b):
        if left == right:
            dims.append(left)
        elif left == 1:
            dims.append(right)
        elif right == 1:
            dims.append(left)
        else:
            raise ValueError(f"incompatible tensor shapes: {a} and {b}")
    return dims[0], dims[1]


def _accumulate_broadcast(target: list[list[float]], source: list[list[float]]) -> None:
    rows, cols = len(target), len(target[0])
    for r, row in enumerate(source):
        for c, value in enumerate(row):
            target[0 if rows == 1 else r][0 if cols == 1 else c] += value


class Tensor:
    """A small rank-2 reverse-mode autodiff tensor."""

    def __init__(self, data: Any, requires_grad: bool = False) -> None:
        self.data = _matrix(data)
        self.requires_grad = bool(requires_grad)
        self.grad: list[list[float]] | None = None
        self._parents: tuple[Tensor, ...] = ()
        self._backward = lambda: None

    @property
    def shape(self) -> tuple[int, int]:
        return _shape(self.data)

    def zero_grad(self) -> None:
        self.grad = [[0.0 for _ in row] for row in self.data]

    def backward(self) -> None:
        if self.shape != (1, 1):
            raise ValueError("backward() requires a scalar tensor; reduce with mean() or sum()")
        topo: list[Tensor] = []
        seen: set[int] = set()

        def visit(node: Tensor) -> None:
            if id(node) in seen:
                return
            seen.add(id(node))
            for parent in node._parents:
                visit(parent)
            topo.append(node)

        visit(self)
        self.grad = [[1.0]]
        for node in reversed(topo):
            node._backward()

    @staticmethod
    def _coerce(other: Any) -> Tensor:
        return other if isinstance(other, Tensor) else Tensor(other)

    def _binary(self, other: Any, operation, grad_self, grad_other) -> Tensor:
        right = self._coerce(other)
        out_shape = _broadcast_shape(self.shape, right.shape)
        result = []
        for r in range(out_shape[0]):
            row = []
            for c in range(out_shape[1]):
                a = self.data[0 if self.shape[0] == 1 else r][0 if self.shape[1] == 1 else c]
                b = right.data[0 if right.shape[0] == 1 else r][0 if right.shape[1] == 1 else c]
                row.append(operation(a, b))
            result.append(row)
        out = Tensor(result, self.requires_grad or right.requires_grad)
        out._parents = (self, right)

        def backward() -> None:
            if out.grad is None:
                return
            if self.requires_grad:
                if self.grad is None:
                    self.zero_grad()
                local = [[0.0 for _ in range(out_shape[1])] for _ in range(out_shape[0])]
                for r in range(out_shape[0]):
                    for c in range(out_shape[1]):
                        a = self.data[0 if self.shape[0] == 1 else r][0 if self.shape[1] == 1 else c]
                        b = right.data[0 if right.shape[0] == 1 else r][0 if right.shape[1] == 1 else c]
                        local[r][c] = out.grad[r][c] * grad_self(a, b)
                _accumulate_broadcast(self.grad, local)
            if right.requires_grad:
                if right.grad is None:
                    right.zero_grad()
                local = [[0.0 for _ in range(out_shape[1])] for _ in range(out_shape[0])]
                for r in range(out_shape[0]):
                    for c in range(out_shape[1]):
                        a = self.data[0 if self.shape[0] == 1 else r][0 if self.shape[1] == 1 else c]
                        b = right.data[0 if right.shape[0] == 1 else r][0 if right.shape[1] == 1 else c]
                        local[r][c] = out.grad[r][c] * grad_other(a, b)
                _accumulate_broadcast(right.grad, local)

        out._backward = backward
        return out

    def __add__(self, other: Any) -> Tensor:
        return self._binary(other, lambda a, b: a + b, lambda a, b: 1.0, lambda a, b: 1.0)

    __radd__ = __add__

    def __sub__(self, other: Any) -> Tensor:
        return self._binary(other, lambda a, b: a - b, lambda a, b: 1.0, lambda a, b: -1.0)

    def __rsub__(self, other: Any) -> Tensor:
        return self._coerce(other).__sub__(self)

    def __mul__(self, other: Any) -> Tensor:
        return self._binary(other, lambda a, b: a * b, lambda a, b: b, lambda a, b: a)

    __rmul__ = __mul__

    def __truediv__(self, other: Any) -> Tensor:
        return self._binary(other, lambda a, b: a / b, lambda a, b: 1.0 / b, lambda a, b: -a / (b * b))

    def __neg__(self) -> Tensor:
        return self * -1.0

    def __pow__(self, power: float) -> Tensor:
        if not isinstance(power, (int, float)):
            raise TypeError("tensor powers must be numeric constants")
        result = [[value ** power for value in row] for row in self.data]
        out = Tensor(result, self.requires_grad)
        out._parents = (self,)

        def backward() -> None:
            if self.requires_grad and out.grad is not None:
                if self.grad is None:
                    self.zero_grad()
                for r in range(self.shape[0]):
                    for c in range(self.shape[1]):
                        base = self.data[r][c]
                        derivative = 0.0 if power == 0 else power * (base ** (power - 1))
                        self.grad[r][c] += out.grad[r][c] * derivative

        out._backward = backward
        return out

    def __matmul__(self, other: Any) -> Tensor:
        right = self._coerce(other)
        if self.shape[1] != right.shape[0]:
            raise ValueError(f"matrix multiplication shape mismatch: {self.shape} @ {right.shape}")
        rows, shared, cols = self.shape[0], self.shape[1], right.shape[1]
        data = [[sum(self.data[r][k] * right.data[k][c] for k in range(shared))
                 for c in range(cols)] for r in range(rows)]
        out = Tensor(data, self.requires_grad or right.requires_grad)
        out._parents = (self, right)

        def backward() -> None:
            if out.grad is None:
                return
            if self.requires_grad:
                if self.grad is None:
                    self.zero_grad()
                for r in range(rows):
                    for k in range(shared):
                        self.grad[r][k] += sum(out.grad[r][c] * right.data[k][c] for c in range(cols))
            if right.requires_grad:
                if right.grad is None:
                    right.zero_grad()
                for k in range(shared):
                    for c in range(cols):
                        right.grad[k][c] += sum(self.data[r][k] * out.grad[r][c] for r in range(rows))

        out._backward = backward
        return out

    def _unary(self, forward, derivative) -> Tensor:
        data = [[forward(value) for value in row] for row in self.data]
        out = Tensor(data, self.requires_grad)
        out._parents = (self,)

        def backward() -> None:
            if self.requires_grad and out.grad is not None:
                if self.grad is None:
                    self.zero_grad()
                for r in range(self.shape[0]):
                    for c in range(self.shape[1]):
                        self.grad[r][c] += out.grad[r][c] * derivative(self.data[r][c], out.data[r][c])

        out._backward = backward
        return out

    def tanh(self) -> Tensor:
        return self._unary(math.tanh, lambda _x, y: 1.0 - y * y)

    def sigmoid(self) -> Tensor:
        def stable(x: float) -> float:
            if x >= 0:
                z = math.exp(-x)
                return 1.0 / (1.0 + z)
            z = math.exp(x)
            return z / (1.0 + z)
        return self._unary(stable, lambda _x, y: y * (1.0 - y))

    def relu(self) -> Tensor:
        return self._unary(lambda x: max(0.0, x), lambda x, _y: 1.0 if x > 0 else 0.0)

    def exp(self) -> Tensor:
        return self._unary(math.exp, lambda _x, y: y)

    def log(self) -> Tensor:
        return self._unary(math.log, lambda x, _y: 1.0 / x)

    def transpose(self) -> Tensor:
        data = [list(row) for row in zip(*self.data)]
        out = Tensor(data, self.requires_grad)
        out._parents = (self,)

        def backward() -> None:
            if self.requires_grad and out.grad is not None:
                if self.grad is None:
                    self.zero_grad()
                for r in range(self.shape[0]):
                    for c in range(self.shape[1]):
                        self.grad[r][c] += out.grad[c][r]

        out._backward = backward
        return out

    @property
    def T(self) -> Tensor:
        return self.transpose()

    def sum(self, axis: int | None = None) -> Tensor:
        if axis is None:
            data = [[sum(sum(row) for row in self.data)]]
        elif axis == 0:
            data = [[sum(self.data[r][c] for r in range(self.shape[0])) for c in range(self.shape[1])]]
        elif axis == 1:
            data = [[sum(row)] for row in self.data]
        else:
            raise ValueError("axis must be None, 0, or 1")
        out = Tensor(data, self.requires_grad)
        out._parents = (self,)

        def backward() -> None:
            if self.requires_grad and out.grad is not None:
                if self.grad is None:
                    self.zero_grad()
                for r in range(self.shape[0]):
                    for c in range(self.shape[1]):
                        if axis is None:
                            self.grad[r][c] += out.grad[0][0]
                        elif axis == 0:
                            self.grad[r][c] += out.grad[0][c]
                        else:
                            self.grad[r][c] += out.grad[r][0]

        out._backward = backward
        return out

    def mean(self) -> Tensor:
        return self.sum() / float(self.shape[0] * self.shape[1])

    def slice_columns(self, start: int, end: int) -> Tensor:
        if start < 0 or end > self.shape[1] or start >= end:
            raise ValueError("column slice is outside tensor bounds")
        out = Tensor([row[start:end] for row in self.data], self.requires_grad)
        out._parents = (self,)

        def backward() -> None:
            if self.requires_grad and out.grad is not None:
                if self.grad is None:
                    self.zero_grad()
                for r in range(self.shape[0]):
                    for c in range(start, end):
                        self.grad[r][c] += out.grad[r][c - start]

        out._backward = backward
        return out

    def rows(self, indices: Sequence[int]) -> Tensor:
        out = Tensor([self.data[index][:] for index in indices], self.requires_grad)
        out._parents = (self,)

        def backward() -> None:
            if self.requires_grad and out.grad is not None:
                if self.grad is None:
                    self.zero_grad()
                for out_index, source_index in enumerate(indices):
                    for col, value in enumerate(out.grad[out_index]):
                        self.grad[source_index][col] += value

        out._backward = backward
        return out

    def to_list(self) -> list[list[float]]:
        return [row[:] for row in self.data]


def mse_loss(prediction: Tensor, target: Any) -> Tensor:
    expected = Tensor(target)
    return ((prediction - expected) ** 2).mean()


def cross_entropy_loss(logits: Tensor, labels: Sequence[int]) -> Tensor:
    if len(labels) != logits.shape[0]:
        raise ValueError("one class label is required per logits row")
    probabilities: list[list[float]] = []
    losses = 0.0
    for row, label in zip(logits.data, labels):
        if not isinstance(label, int) or label < 0 or label >= len(row):
            raise ValueError("class label is outside the logits range")
        maximum = max(row)
        exps = [math.exp(value - maximum) for value in row]
        denominator = sum(exps)
        probs = [value / denominator for value in exps]
        probabilities.append(probs)
        losses -= math.log(max(probs[label], 1e-15))
    out = Tensor([[losses / len(labels)]], logits.requires_grad)
    out._parents = (logits,)

    def backward() -> None:
        if logits.requires_grad and out.grad is not None:
            if logits.grad is None:
                logits.zero_grad()
            scale = out.grad[0][0] / len(labels)
            for r, label in enumerate(labels):
                for c, probability in enumerate(probabilities[r]):
                    logits.grad[r][c] += scale * (probability - (1.0 if c == label else 0.0))

    out._backward = backward
    return out


class Linear:
    def __init__(self, input_size: int, output_size: int, rng: random.Random) -> None:
        if input_size <= 0 or output_size <= 0:
            raise ValueError("layer dimensions must be positive")
        scale = math.sqrt(2.0 / (input_size + output_size))
        self.weight = Tensor([[rng.uniform(-scale, scale) for _ in range(output_size)]
                              for _ in range(input_size)], True)
        self.bias = Tensor([[0.0] * output_size], True)

    def __call__(self, inputs: Tensor) -> Tensor:
        return inputs @ self.weight + self.bias

    def named_parameters(self, prefix: str) -> dict[str, Tensor]:
        return {f"{prefix}.weight": self.weight, f"{prefix}.bias": self.bias}


class Model:
    name = "Model"
    model_id = "model"

    def named_parameters(self) -> dict[str, Tensor]:
        raise NotImplementedError

    def parameters(self) -> list[Tensor]:
        return list(self.named_parameters().values())

    def zero_grad(self) -> None:
        for parameter in self.parameters():
            parameter.zero_grad()

    def state_dict(self) -> dict[str, list[list[float]]]:
        return {name: parameter.to_list() for name, parameter in self.named_parameters().items()}

    def load_state_dict(self, state: dict[str, Any]) -> None:
        parameters = self.named_parameters()
        if set(state) != set(parameters):
            raise ValueError("checkpoint parameter names do not match this model")
        for name, parameter in parameters.items():
            value = _matrix(state[name])
            if _shape(value) != parameter.shape:
                raise ValueError(f"checkpoint shape mismatch for {name}")
            parameter.data = value

    def save(self, path: str | Path) -> None:
        save_checkpoint(self, path)

    def __call__(self, inputs: Tensor | Any) -> Tensor:
        raise NotImplementedError


class Balam(Model):
    """Dense feed-forward network for regression and classification."""
    name, model_id = "Balam", "balam"

    def __init__(self, input_size: int, output_size: int, hidden_size: int = 24, seed: int = 7) -> None:
        rng = random.Random(seed)
        self.input_size, self.output_size, self.hidden_size = input_size, output_size, hidden_size
        self.hidden = Linear(input_size, hidden_size, rng)
        self.output = Linear(hidden_size, output_size, rng)

    def __call__(self, inputs: Tensor | Any) -> Tensor:
        x = inputs if isinstance(inputs, Tensor) else Tensor(inputs)
        if x.shape[1] != self.input_size:
            raise ValueError("Balam input width mismatch")
        return self.output(self.hidden(x).tanh())

    def named_parameters(self) -> dict[str, Tensor]:
        return {**self.hidden.named_parameters("hidden"), **self.output.named_parameters("output")}


class ChinchSopioM(Model):
    """Elman recurrent network with bounded, fixed-length flattened sequences."""
    name, model_id = "Chinch Sopio-M", "chinch-sopio-m"

    def __init__(self, input_size: int, output_size: int, sequence_length: int = 4,
                 hidden_size: int = 16, seed: int = 11) -> None:
        if sequence_length < 1:
            raise ValueError("sequence_length must be positive")
        rng = random.Random(seed)
        self.input_size, self.output_size = input_size, output_size
        self.sequence_length, self.hidden_size = sequence_length, hidden_size
        self.input_weight = Tensor([[rng.uniform(-0.25, 0.25) for _ in range(hidden_size)]
                                    for _ in range(input_size)], True)
        self.state_weight = Tensor([[rng.uniform(-0.25, 0.25) for _ in range(hidden_size)]
                                    for _ in range(hidden_size)], True)
        self.bias = Tensor([[0.0] * hidden_size], True)
        self.output = Linear(hidden_size, output_size, rng)

    def __call__(self, inputs: Tensor | Any) -> Tensor:
        x = inputs if isinstance(inputs, Tensor) else Tensor(inputs)
        if x.shape[1] != self.input_size * self.sequence_length:
            raise ValueError("Chinch Sopio-M expects flattened fixed-length sequences")
        state = Tensor([[0.0] * self.hidden_size for _ in range(x.shape[0])])
        for step in range(self.sequence_length):
            frame = x.slice_columns(step * self.input_size, (step + 1) * self.input_size)
            state = (frame @ self.input_weight + state @ self.state_weight + self.bias).tanh()
        return self.output(state)

    def named_parameters(self) -> dict[str, Tensor]:
        return {"input_weight": self.input_weight, "state_weight": self.state_weight,
                "bias": self.bias, **self.output.named_parameters("output")}


class JJUUy(Model):
    """Dense self-supervised autoencoder; target is the input itself."""
    name, model_id = "JJUUy", "jjuuy"

    def __init__(self, input_size: int, latent_size: int = 4, seed: int = 13) -> None:
        rng = random.Random(seed)
        self.input_size, self.latent_size = input_size, latent_size
        self.encoder = Linear(input_size, latent_size, rng)
        self.decoder = Linear(latent_size, input_size, rng)

    def encode(self, inputs: Tensor | Any) -> Tensor:
        x = inputs if isinstance(inputs, Tensor) else Tensor(inputs)
        return self.encoder(x).tanh()

    def __call__(self, inputs: Tensor | Any) -> Tensor:
        return self.decoder(self.encode(inputs)).tanh()

    def named_parameters(self) -> dict[str, Tensor]:
        return {**self.encoder.named_parameters("encoder"), **self.decoder.named_parameters("decoder")}


class BellAMI(Model):
    """Trainable radial-basis network with Gaussian basis functions."""
    name, model_id = "Bell AMI", "bell-ami"

    def __init__(self, input_size: int, output_size: int, basis_count: int = 12,
                 gamma: float = 0.5, seed: int = 17) -> None:
        if gamma <= 0:
            raise ValueError("gamma must be positive")
        rng = random.Random(seed)
        self.input_size, self.output_size = input_size, output_size
        self.basis_count, self.gamma = basis_count, gamma
        self.centers = Tensor([[rng.uniform(-1.0, 1.0) for _ in range(input_size)]
                               for _ in range(basis_count)], True)
        self.output = Linear(basis_count, output_size, rng)

    def __call__(self, inputs: Tensor | Any) -> Tensor:
        x = inputs if isinstance(inputs, Tensor) else Tensor(inputs)
        if x.shape[1] != self.input_size:
            raise ValueError("Bell AMI input width mismatch")
        x2 = (x * x).sum(axis=1)
        c2 = (self.centers * self.centers).sum(axis=1).T
        distances = x2 + c2 - 2.0 * (x @ self.centers.T)
        basis = (-self.gamma * distances).exp()
        return self.output(basis)

    def named_parameters(self) -> dict[str, Tensor]:
        return {"centers": self.centers, **self.output.named_parameters("output")}


class UMenYART(Model):
    """Residual multilayer network with a learned skip projection."""
    name, model_id = "U men YART", "u-men-yart"

    def __init__(self, input_size: int, output_size: int, hidden_size: int = 24, seed: int = 19) -> None:
        rng = random.Random(seed)
        self.input_size, self.output_size, self.hidden_size = input_size, output_size, hidden_size
        self.first = Linear(input_size, hidden_size, rng)
        self.second = Linear(hidden_size, hidden_size, rng)
        self.skip = Linear(input_size, hidden_size, rng)
        self.output = Linear(hidden_size, output_size, rng)

    def __call__(self, inputs: Tensor | Any) -> Tensor:
        x = inputs if isinstance(inputs, Tensor) else Tensor(inputs)
        residual = self.second(self.first(x).tanh()).tanh() + self.skip(x)
        return self.output(residual.tanh())

    def named_parameters(self) -> dict[str, Tensor]:
        return {**self.first.named_parameters("first"), **self.second.named_parameters("second"),
                **self.skip.named_parameters("skip"), **self.output.named_parameters("output")}


class SoniSpros(Model):
    """Self-organizing map trained by unsupervised competitive learning."""
    name, model_id = "Soni Spros", "soni-spros"

    def __init__(self, input_size: int, units: int = 12, seed: int = 23) -> None:
        if units < 2:
            raise ValueError("Soni Spros requires at least two units")
        rng = random.Random(seed)
        self.input_size, self.units = input_size, units
        self.weights = [[rng.uniform(-1.0, 1.0) for _ in range(input_size)] for _ in range(units)]

    def __call__(self, inputs: Tensor | Any) -> Tensor:
        x = inputs if isinstance(inputs, Tensor) else Tensor(inputs)
        if x.shape[1] != self.input_size:
            raise ValueError("Soni Spros input width mismatch")
        return Tensor([[float(self.winner(row))] for row in x.data])

    def winner(self, sample: Sequence[float]) -> int:
        return min(range(self.units), key=lambda unit: sum((a - b) ** 2 for a, b in zip(sample, self.weights[unit])))

    def fit(self, data: Tensor | Any, epochs: int = 40, learning_rate: float = 0.35,
            radius: float | None = None, seed: int = 29) -> list[dict[str, float]]:
        x = data if isinstance(data, Tensor) else Tensor(data)
        if x.shape[1] != self.input_size or epochs < 1 or not 0.0 < learning_rate <= 1.0:
            raise ValueError("invalid Soni Spros training data or hyperparameters")
        rng = random.Random(seed)
        initial_radius = float(radius if radius is not None else max(1, self.units / 3))
        if initial_radius <= 0 or not math.isfinite(initial_radius):
            raise ValueError("radius must be finite and positive")
        history = []
        for epoch in range(epochs):
            order = list(range(x.shape[0]))
            rng.shuffle(order)
            progress = epoch / max(1, epochs - 1)
            rate = learning_rate * (1.0 - 0.8 * progress)
            current_radius = max(0.5, initial_radius * (1.0 - progress))
            error = 0.0
            for index in order:
                sample = x.data[index]
                winner = self.winner(sample)
                error += sum((a - b) ** 2 for a, b in zip(sample, self.weights[winner]))
                for unit, prototype in enumerate(self.weights):
                    distance = abs(unit - winner)
                    influence = math.exp(-(distance * distance) / (2.0 * current_radius * current_radius))
                    step = rate * influence
                    for col in range(self.input_size):
                        prototype[col] += step * (sample[col] - prototype[col])
            history.append({"epoch": float(epoch + 1), "quantization_error": error / x.shape[0]})
        return history

    def named_parameters(self) -> dict[str, Tensor]:
        return {"prototypes": Tensor(self.weights)}

    def parameters(self) -> list[Tensor]:
        return []  # SOM prototypes are updated by competitive learning, not backpropagation.

    def state_dict(self) -> dict[str, list[list[float]]]:
        return {"prototypes": [row[:] for row in self.weights]}

    def load_state_dict(self, state: dict[str, Any]) -> None:
        if set(state) != {"prototypes"}:
            raise ValueError("checkpoint parameter names do not match Soni Spros")
        values = _matrix(state["prototypes"])
        if len(values) != self.units or len(values[0]) != self.input_size:
            raise ValueError("checkpoint shape mismatch for Soni Spros prototypes")
        self.weights = values


class Pbravanchio(Model):
    """Gated dense network that learns a content path and an input-dependent gate."""
    name, model_id = "Pbravanchio", "pbravanchio"

    def __init__(self, input_size: int, output_size: int, hidden_size: int = 24, seed: int = 31) -> None:
        rng = random.Random(seed)
        self.input_size, self.output_size, self.hidden_size = input_size, output_size, hidden_size
        self.content = Linear(input_size, hidden_size, rng)
        self.gate = Linear(input_size, hidden_size, rng)
        self.output = Linear(hidden_size, output_size, rng)

    def __call__(self, inputs: Tensor | Any) -> Tensor:
        x = inputs if isinstance(inputs, Tensor) else Tensor(inputs)
        hidden = self.content(x).tanh() * self.gate(x).sigmoid()
        return self.output(hidden)

    def named_parameters(self) -> dict[str, Tensor]:
        return {**self.content.named_parameters("content"), **self.gate.named_parameters("gate"),
                **self.output.named_parameters("output")}


class EVANJELLY(Model):
    """Jointly trained ensemble of independent Balam subnetworks."""
    name, model_id = "EVANJELLY", "evanjelly"

    def __init__(self, input_size: int, output_size: int, hidden_size: int = 20,
                 members: int = 3, seed: int = 37) -> None:
        if members < 2:
            raise ValueError("EVANJELLY requires at least two ensemble members")
        self.input_size, self.output_size, self.hidden_size, self.members_count = input_size, output_size, hidden_size, members
        self.members = [Balam(input_size, output_size, hidden_size, seed + index * 101) for index in range(members)]

    def __call__(self, inputs: Tensor | Any) -> Tensor:
        x = inputs if isinstance(inputs, Tensor) else Tensor(inputs)
        predictions = [member(x) for member in self.members]
        total = predictions[0]
        for prediction in predictions[1:]:
            total = total + prediction
        return total / float(len(predictions))

    def named_parameters(self) -> dict[str, Tensor]:
        result = {}
        for index, member in enumerate(self.members):
            result.update({f"member_{index}.{name}": value for name, value in member.named_parameters().items()})
        return result


MODEL_CATALOG = (
    ("Balam", "balam", "Dense feed-forward network", "supervised"),
    ("Chinch Sopio-M", "chinch-sopio-m", "Fixed-window recurrent network", "supervised sequence"),
    ("JJUUy", "jjuuy", "Self-supervised dense autoencoder", "self-supervised"),
    ("Bell AMI", "bell-ami", "Gaussian radial-basis network", "supervised"),
    ("U men YART", "u-men-yart", "Residual dense network", "supervised"),
    ("Soni Spros", "soni-spros", "Self-organizing map", "unsupervised"),
    ("Pbravanchio", "pbravanchio", "Gated dense network", "supervised"),
    ("EVANJELLY", "evanjelly", "Jointly trained neural ensemble", "supervised"),
)


def create_model(name: str, input_size: int, output_size: int | None = None, **options: Any) -> Model:
    key = name.strip().casefold().replace(" ", "-")
    if key in {"balam"}:
        return Balam(input_size, output_size or 1, **options)
    if key in {"chinch-sopio-m", "chinch-sopio_m"}:
        return ChinchSopioM(input_size, output_size or 1, **options)
    if key == "jjuuy":
        return JJUUy(input_size, **options)
    if key in {"bell-ami", "bellami"}:
        return BellAMI(input_size, output_size or 1, **options)
    if key in {"u-men-yart", "umen-yart"}:
        return UMenYART(input_size, output_size or 1, **options)
    if key in {"soni-spros", "sonispros"}:
        return SoniSpros(input_size, **options)
    if key == "pbravanchio":
        return Pbravanchio(input_size, output_size or 1, **options)
    if key == "evanjelly":
        return EVANJELLY(input_size, output_size or 1, **options)
    raise ValueError(f"unknown Reaper neural model: {name}")


class Optimizer:
    def __init__(self, parameters: Iterable[Tensor], learning_rate: float) -> None:
        self.parameters = list(parameters)
        if not self.parameters or learning_rate <= 0 or not math.isfinite(learning_rate):
            raise ValueError("optimizer requires parameters and a finite positive learning rate")
        self.learning_rate = learning_rate

    def step(self) -> None:
        raise NotImplementedError


class SGD(Optimizer):
    def __init__(self, parameters: Iterable[Tensor], learning_rate: float = 0.03, momentum: float = 0.0) -> None:
        super().__init__(parameters, learning_rate)
        if not 0.0 <= momentum < 1.0:
            raise ValueError("momentum must be in [0, 1)")
        self.momentum = momentum
        self.velocity = {id(p): [[0.0 for _ in row] for row in p.data] for p in self.parameters}

    def step(self) -> None:
        for parameter in self.parameters:
            if parameter.grad is None:
                continue
            velocity = self.velocity[id(parameter)]
            for r in range(parameter.shape[0]):
                for c in range(parameter.shape[1]):
                    velocity[r][c] = self.momentum * velocity[r][c] + parameter.grad[r][c]
                    parameter.data[r][c] -= self.learning_rate * velocity[r][c]


class Adam(Optimizer):
    def __init__(self, parameters: Iterable[Tensor], learning_rate: float = 0.01,
                 beta1: float = 0.9, beta2: float = 0.999, epsilon: float = 1e-8) -> None:
        super().__init__(parameters, learning_rate)
        if not 0.0 < beta1 < 1.0 or not 0.0 < beta2 < 1.0 or epsilon <= 0:
            raise ValueError("invalid Adam hyperparameters")
        self.beta1, self.beta2, self.epsilon, self.step_count = beta1, beta2, epsilon, 0
        self.first = {id(p): [[0.0 for _ in row] for row in p.data] for p in self.parameters}
        self.second = {id(p): [[0.0 for _ in row] for row in p.data] for p in self.parameters}

    def step(self) -> None:
        self.step_count += 1
        for parameter in self.parameters:
            if parameter.grad is None:
                continue
            first, second = self.first[id(parameter)], self.second[id(parameter)]
            for r in range(parameter.shape[0]):
                for c in range(parameter.shape[1]):
                    gradient = parameter.grad[r][c]
                    first[r][c] = self.beta1 * first[r][c] + (1.0 - self.beta1) * gradient
                    second[r][c] = self.beta2 * second[r][c] + (1.0 - self.beta2) * gradient * gradient
                    m_hat = first[r][c] / (1.0 - self.beta1 ** self.step_count)
                    v_hat = second[r][c] / (1.0 - self.beta2 ** self.step_count)
                    parameter.data[r][c] -= self.learning_rate * m_hat / (math.sqrt(v_hat) + self.epsilon)


@dataclass
class TrainingResult:
    history: list[dict[str, float]]
    best_loss: float
    epochs_completed: int


class Trainer:
    """Deterministic mini-batch trainer for models in this module."""

    def __init__(self, seed: int = 41) -> None:
        self.seed = seed

    def fit(self, model: Model, inputs: Any, targets: Any | None = None, *, epochs: int = 100,
            batch_size: int = 16, learning_rate: float = 0.02, optimizer: str = "adam",
            loss: str = "mse", shuffle: bool = True, patience: int = 0,
            validation_data: tuple[Any, Any] | None = None) -> TrainingResult:
        x = inputs if isinstance(inputs, Tensor) else Tensor(inputs)
        if x.shape[1] <= 0 or epochs < 1 or batch_size < 1 or patience < 0:
            raise ValueError("invalid training dimensions or hyperparameters")
        if isinstance(model, SoniSpros):
            if targets is not None:
                raise ValueError("Soni Spros is unsupervised and does not accept targets")
            history = model.fit(x, epochs=epochs, learning_rate=learning_rate, seed=self.seed)
            return TrainingResult(history, history[-1]["quantization_error"], len(history))
        if targets is None:
            if isinstance(model, JJUUy):
                y = x
            else:
                raise ValueError("supervised models require targets; JJUUy uses inputs as self-supervised targets")
        else:
            y = targets if isinstance(targets, Tensor) else Tensor(targets)
        if x.shape[0] != y.shape[0]:
            raise ValueError("input and target row counts must match")
        if optimizer.casefold() == "adam":
            update = Adam(model.parameters(), learning_rate)
        elif optimizer.casefold() == "sgd":
            update = SGD(model.parameters(), learning_rate)
        else:
            raise ValueError("optimizer must be 'adam' or 'sgd'")
        rng = random.Random(self.seed)
        history: list[dict[str, float]] = []
        best_loss = math.inf
        best_state = model.state_dict()
        stale_epochs = 0
        for epoch in range(epochs):
            indices = list(range(x.shape[0]))
            if shuffle:
                rng.shuffle(indices)
            for offset in range(0, len(indices), batch_size):
                batch_indices = indices[offset:offset + batch_size]
                batch_x = x.rows(batch_indices)
                batch_y = y.rows(batch_indices)
                prediction = model(batch_x)
                if loss == "mse":
                    objective = mse_loss(prediction, batch_y)
                elif loss == "cross_entropy":
                    raw_labels = [row[0] for row in batch_y.data]
                    if any(not value.is_integer() for value in raw_labels):
                        raise ValueError("cross-entropy targets must be integer class indices")
                    labels = [int(value) for value in raw_labels]
                    objective = cross_entropy_loss(prediction, labels)
                else:
                    raise ValueError("loss must be 'mse' or 'cross_entropy'")
                model.zero_grad()
                objective.backward()
                update.step()
            measured = self._measure(model, x, y, loss)
            record = {"epoch": float(epoch + 1), "loss": measured}
            if validation_data is not None:
                vx, vy = validation_data
                record["validation_loss"] = self._measure(model, Tensor(vx), Tensor(vy), loss)
                monitored = record["validation_loss"]
            else:
                monitored = measured
            history.append(record)
            if monitored < best_loss:
                best_loss, best_state, stale_epochs = monitored, model.state_dict(), 0
            else:
                stale_epochs += 1
            if patience and stale_epochs >= patience:
                break
        if patience:
            model.load_state_dict(best_state)
        return TrainingResult(history, best_loss, len(history))

    @staticmethod
    def _measure(model: Model, inputs: Tensor, targets: Tensor, loss: str) -> float:
        prediction = model(inputs)
        if loss == "mse":
            return mse_loss(prediction, targets).data[0][0]
        raw_labels = [row[0] for row in targets.data]
        if any(not value.is_integer() for value in raw_labels):
            raise ValueError("cross-entropy targets must be integer class indices")
        labels = [int(value) for value in raw_labels]
        return cross_entropy_loss(prediction, labels).data[0][0]


def save_checkpoint(model: Model, path: str | Path, metadata: dict[str, Any] | None = None) -> None:
    destination = Path(path)
    destination.parent.mkdir(parents=True, exist_ok=True)
    payload = {"schema": SCHEMA_VERSION, "model_id": model.model_id,
               "state": model.state_dict(), "metadata": metadata or {}}
    encoded = json.dumps(payload, ensure_ascii=False, separators=(",", ":"), allow_nan=False)
    temporary_path = None
    try:
        with tempfile.NamedTemporaryFile("w", encoding="utf-8", dir=destination.parent,
                                         delete=False, newline="\n") as stream:
            temporary_path = Path(stream.name)
            stream.write(encoded)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_path, destination)
    finally:
        if temporary_path is not None and temporary_path.exists():
            temporary_path.unlink()


def load_checkpoint(model: Model, path: str | Path) -> dict[str, Any]:
    with Path(path).open("r", encoding="utf-8") as stream:
        payload = json.load(stream)
    if not isinstance(payload, dict) or payload.get("schema") != SCHEMA_VERSION:
        raise ValueError("unsupported or malformed Reaper neural checkpoint")
    if payload.get("model_id") != model.model_id:
        raise ValueError("checkpoint belongs to a different neural model")
    state = payload.get("state")
    if not isinstance(state, dict):
        raise ValueError("checkpoint state must be an object")
    model.load_state_dict(state)
    metadata = payload.get("metadata", {})
    return metadata if isinstance(metadata, dict) else {}


def model_catalog() -> list[dict[str, str]]:
    return [{"name": name, "id": model_id, "architecture": architecture, "learning": learning}
            for name, model_id, architecture, learning in MODEL_CATALOG]


def run_self_test() -> dict[str, Any]:
    samples = [[float(value), float(value % 3)] for value in range(-8, 9)]
    targets = [[2.0 * row[0] - 0.5 * row[1]] for row in samples]
    model = Balam(2, 1, hidden_size=12, seed=5)
    before = mse_loss(model(Tensor(samples)), Tensor(targets)).data[0][0]
    trained = Trainer(seed=5).fit(model, samples, targets, epochs=140, batch_size=8, learning_rate=0.025)
    after = mse_loss(model(Tensor(samples)), Tensor(targets)).data[0][0]
    if not after < before:
        raise RuntimeError("Balam self-test failed: loss did not decrease")
    autoencoder = JJUUy(2, latent_size=1, seed=3)
    auto = Trainer(seed=3).fit(autoencoder, samples, epochs=10, learning_rate=0.01)
    som = SoniSpros(2, units=5, seed=9)
    unsupervised = Trainer(seed=9).fit(som, samples, epochs=5)
    return {"status": "passed", "balam_loss_before": before, "balam_loss_after": after,
            "balam_epochs": trained.epochs_completed, "jjuuy_loss_after": auto.history[-1]["loss"],
            "soni_spros_quantization_error": unsupervised.history[-1]["quantization_error"]}


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="reaper-neural", description="Offline neural learning tools for Reaper")
    parser.add_argument("command", choices=("catalog", "self-test"), nargs="?", default="catalog")
    args = parser.parse_args(argv)
    if args.command == "catalog":
        print(json.dumps(model_catalog(), ensure_ascii=False, indent=2))
        return 0
    try:
        print(json.dumps(run_self_test(), ensure_ascii=False, indent=2))
        return 0
    except Exception as error:  # CLI boundary: convert test failure into a non-zero exit.
        parser.exit(1, f"reaper-neural self-test failed: {error}\n")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())