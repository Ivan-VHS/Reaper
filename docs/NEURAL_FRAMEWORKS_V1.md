# Reaper Neural Frameworks v1

**Status: Partial — executable first-party CPU reference engine.**

Reaper now has an in-repository neural-learning module at `reaper/neural.py`. It is an offline implementation: it uses the Python standard library only, downloads no models, calls no hosted AI APIs, and does not depend on NumPy, PyTorch, TensorFlow or another external neural framework.

The eight names are eight model families in one shared framework, not eight unrelated runtimes. They share the same rank-2 tensor/autodiff core, training loop, optimizers and JSON checkpoint format.

## Model catalogue

| Model | Architecture | Learning mode |
|---|---|---|
| Balam | Dense feed-forward network | Supervised |
| Chinch Sopio-M | Fixed-window Elman recurrent network | Supervised sequence prediction |
| JJUUy | Dense encoder/decoder | Self-supervised reconstruction; target defaults to input |
| Bell AMI | Gaussian radial-basis network | Supervised |
| U men YART | Residual dense network with learned skip projection | Supervised |
| Soni Spros | One-dimensional self-organizing map | Unsupervised competitive learning |
| Pbravanchio | Gated dense network | Supervised |
| EVANJELLY | Jointly trained ensemble of Balam subnetworks | Supervised |

## Executable capabilities

- Rank-2 tensors with reverse-mode automatic differentiation: broadcasting, element-wise arithmetic, matrix multiplication, transpose, reductions, slicing, `tanh`, sigmoid, ReLU, exponential and logarithm.
- Dense, recurrent, radial-basis, residual, gated, autoencoder, self-organizing-map and ensemble models.
- Mini-batch training with deterministic shuffling, Adam or SGD, mean-squared-error or multiclass cross-entropy, optional validation data and patience-based early stopping.
- Unsupervised SOM training and quantization-error history.
- Atomic JSON checkpoints with schema/model identity checks. Checkpoints never use Python pickle.
- A local model catalogue and executable self-test command.

## Quick start

```python
from reaper.neural import Balam, Trainer, load_checkpoint

features = [[0.0, 0.0], [1.0, 0.0], [0.0, 1.0], [1.0, 1.0]]
targets = [[0.0], [2.0], [-1.0], [1.0]]

model = Balam(input_size=2, output_size=1, hidden_size=16, seed=7)
result = Trainer(seed=7).fit(
    model,
    features,
    targets,
    epochs=200,
    batch_size=4,
    learning_rate=0.02,
    optimizer="adam",
    loss="mse",
)
model.save("balam.checkpoint.json")
print(result.history[-1]["loss"])
```

For JJUUy, targets may be omitted because the input is also the reconstruction target. For Soni Spros, omit labels and call `Trainer.fit(model, features, epochs=...)`; it performs unsupervised competitive learning. Chinch Sopio-M expects each input row to contain `sequence_length * input_size` flattened values.

## CLI

```sh
reaper-neural catalog
reaper-neural self-test
# Equivalent before installation:
python -m reaper.neural self-test
```

## Boundaries and next gates

This v1 reference implementation is CPU-only and intentionally uses a small rank-2 tensor model. It does not claim GPU acceleration, convolutional image models, transformer/attention layers, distributed training, mixed precision, automatic label generation, natural-language understanding, or a production-scale data loader. The recurrent model consumes fixed-length flattened windows. The engine learns only from data explicitly provided to its local training API; it does not silently collect files or user activity.

The Python package API and CLI are executable. A native C17 kernel, GPU backend, Reaper `.rpr` language-level neural syntax, Studio training UI, and VM/native parity are not implemented by this increment. Those require separate host/compiler contracts and regression suites; they must not be implied by the existence of this module.

## Verification

```sh
python -m unittest discover -s tests -p 'test_neural.py' -v
python -m reaper.neural self-test
```

The tests cover tensor gradients, broadcast accumulation, cross-entropy gradients, all eight model factories, supervised and unsupervised training, recurrent input layout, checkpoint round-trips and invalid-input rejection. Passing these focused tests qualifies only this Python CPU reference slice.