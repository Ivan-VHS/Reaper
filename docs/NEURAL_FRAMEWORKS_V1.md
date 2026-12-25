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

## Reaper Vision Tensor v1

The new reaper.vision reference runtime extends the existing rank-2 reverse-mode Tensor engine without changing the original neural API. Image tensors use an explicit NCHW contract flattened into one channel-first row per sample. This keeps the current autodiff, Adam and JSON checkpoint implementation compatible while adding differentiable image operators.

Implemented operators and model path:

- Conv2d: differentiable im2col + Reaper matrix multiplication; padding, stride and gradient scatter are covered by tests.
- Spatial operators: average pooling, nearest-neighbor upsampling, channel-condition injection and NCHW/token conversion.
- MultiHeadAttention: stable row-wise softmax, self-attention and cross-attention; attention residual and LayerNorm gradients.
- ReaperConvVAE: convolutional encoder, learned mean/log-variance heads, reparameterization, convolutional decoder and reconstruction + KL objective.
- ReaperDiffusionUNet: residual convolution blocks, sinusoidal timestep embeddings, attention at the downsampled latent bottleneck and skip-connected decode path.
- DiffusionScheduler, DiffusionTrainer and sample_ddpm: linear-beta forward noising, epsilon-prediction training, Adam/gradient clipping, posterior-variance reverse sampling and deterministic seeds.
- Local image directory loading and PNG sample writing through optional Pillow; checkpoints use Reaper's JSON state format, never pickle.

## Training from a local image set

Install the image I/O extra:

~~~sh
python -m pip install -e '.[vision]'
~~~

Train a small convolutional VAE first (the reference implementation is intentionally capped at 128 × 128):

~~~sh
reaper-vision train-vae --data ./dataset --width 16 --height 16 --channels 3 --epochs 20 --batch-size 4 --checkpoint ./checkpoints/reaper-vae.json
~~~

Then freeze the VAE encoder, prepare latent maps and train the DDPM denoiser:

~~~sh
# Unconditional latent DDPM
reaper-vision train-diffusion --data ./dataset --vae-checkpoint ./checkpoints/reaper-vae.json --epochs 40 --batch-size 4 --timesteps 100 --checkpoint ./checkpoints/reaper-latent-ddpm.json

# Caption-conditioned DDPM: each image requires a same-stem UTF-8 .txt file
reaper-vision train-diffusion --data ./captioned-dataset --vae-checkpoint ./checkpoints/reaper-vae.json --captions --epochs 40 --batch-size 4 --timesteps 100 --max-vocab 4096 --max-text-tokens 64 --checkpoint ./checkpoints/reaper-caption-ddpm.json

# Caption-conditioned DDPM: each image needs a same-stem UTF-8 .txt file
reaper-vision train-diffusion --data ./captioned-dataset --vae-checkpoint ./checkpoints/reaper-vae.json --captions --epochs 40 --batch-size 4 --timesteps 100 --max-vocab 4096 --max-text-tokens 64 --checkpoint ./checkpoints/reaper-caption-ddpm.json
~~~

Generate images from the trained checkpoints:

~~~sh
# Unconditional sampling
reaper-vision sample --vae-checkpoint ./checkpoints/reaper-vae.json --diffusion-checkpoint ./checkpoints/reaper-latent-ddpm.json --count 4 --seed 2026 --output ./generated

# Caption-conditioned sampling from the local vocabulary learned during training
reaper-vision sample --vae-checkpoint ./checkpoints/reaper-vae.json --diffusion-checkpoint ./checkpoints/reaper-caption-ddpm.json --prompt "a red fox standing in fresh snow" --count 4 --seed 2026 --output ./generated-captioned

# Caption-conditioned sampling from the locally learned vocabulary
reaper-vision sample --vae-checkpoint ./checkpoints/reaper-vae.json --diffusion-checkpoint ./checkpoints/reaper-caption-ddpm.json --prompt "a red fox standing in fresh snow" --count 4 --seed 2026 --output ./generated-captioned
~~~

The Reaper .rpr module remains the training-work-order/control plane at reaper/generative/vision_training.rpr. The executable reference trainer is reaper.vision; the .rpr contract validates model geometry, optimizer/training bounds, checkpoint paths and the explicit local-host action boundary.

## Exact maturity boundary

This is a trainable convolutional VAE + latent DDPM reference stack with optional locally learned caption conditioning, but it is a small CPU reference backend, not a production GPU training stack. Image I/O requires Pillow; tensor math does not require PyTorch or NumPy. It has a 128-pixel edge limit, a 256-token attention limit, list-backed tensors, no CUDA kernels, no mixed precision, no distributed training, no EMA checkpoint, and no high-resolution tiled VAE. Caption conditioning uses a small word-level vocabulary learned from adjacent UTF-8 .txt sidecars, trainable word/position embeddings and cross-attention. It does not use pretrained CLIP/T5, tokenizers, text encoders or classifier-free guidance; its prompt semantics are limited by the vocabulary and captions supplied during training. It cannot train an SDXL- or Animagine-quality foundation model or replace their quality with a few epochs. A GPU/native kernel backend, stronger pretrained or substantially larger trainable text encoder, EMA, high-resolution image pipeline and quality benchmark suite remain production gates.
