# Reaper AI Primitives v1

**Contract:** `reaper.ai-primitives.v1`  
**Canonical source:** `stdlib/ai_primitives.rpr`  
**Conformance fixture:** `examples/ai_primitives.rpr`  
**Execution:** deterministic, bounded Reaper reference runtime  
**Status:** implemented reference primitives; not a general-purpose DL framework or accelerator backend.

## Implemented source functions

| Domain | Functions |
|---|---|
| Numerical foundation | `exp_bounded`, `log_bounded`, `sqrt_bounded`, `vector_sum`, `vector_mean`, `vector_dot`, `vector_norm`, `cosine_similarity` |
| Activations | `sigmoid`, `tanh`, `relu`, `leaky_relu`, `elu`, `gelu`, `swish`, `softmax` |
| Tensor/matrix | `validate_vector`, `validate_matrix`, `matrix_transpose`, `matrix_matmul`, `layer_norm` |
| Learning | `mse_loss`, `cross_entropy_loss`, `adam_scalar`, `q_learning_update` |
| Attention | `scaled_dot_product_attention` (single query, key/value row sets) |
| Vision | `conv1d_valid`, `max_pool1d`, `avg_pool1d` |
| Retrieval/token metadata | `nearest_embedding`, `vocab_lookup` |
| Evaluation | `argmax`, `accuracy` |

## Numerical contracts

- Inputs are bounded and validated before computation. Matrices must be rectangular; all vectors and rows are finite and bounded.
- `exp_bounded` uses a fixed 32-term series on [-10, 10]. `log_bounded` range-reduces around one and uses a bounded odd-power series.
- `softmax` subtracts the largest logit before exponentiation.
- `layer_norm` computes population variance and uses a caller-supplied positive epsilon.
- `scaled_dot_product_attention` implements a single-head (QK^T / \sqrt{d}) score, stable softmax and weighted value reduction.
- `matrix_matmul` and convolution use deterministic index order. Training helpers return new scalar/state values rather than mutating caller data.

## Deliberate boundaries

This release does not implement model file parsing, ONNX/Safetensors/GGUF loading, a general tensor storage engine, Transformer graph compilation, GPU/CUDA/TPU/NPU dispatch, distributed training, production BPE/WordPiece/SentencePiece tokenizers, image/video/audio pipelines, or a hosted LLM. Those require independent format, allocator, operator, device and security adapters. The functions here are executable mathematical building blocks, not a claim that every AI term in the larger AI glossary is already operational.

## Run

```sh
python -m reaper --check examples/ai_primitives.rpr
python -m reaper examples/ai_primitives.rpr
python -m reaper --engine vm examples/ai_primitives.rpr
```
