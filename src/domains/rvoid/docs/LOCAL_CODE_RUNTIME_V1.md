# RVoid Local Code Transformer Runtime v1

**Owner:** Reaper / RVoid  
**Implementation:** \`reaper/rvoid/\`  
**Status:** local Transformer inference and offline pretraining implementation added; no pretrained RVoid model artifact is included in this source change.

## What is implemented

- A decoder-only Transformer with token embeddings, pre-normalized RMSNorm, RoPE, grouped-query causal self-attention, SwiGLU feed-forward blocks and tied/untied output projection.
- Incremental autoregressive decoding with a per-layer KV cache. The prompt is prefetched once; subsequent generation steps process one token.
- A deterministic UTF-8 byte-level BPE tokenizer with corpus-trained merge rules and lossless byte reconstruction.
- Local greedy, temperature, top-k, top-p and repetition-penalty sampling.
- A non-executable checkpoint format: JSON metadata plus NumPy NPZ tensors. Loading uses \`allow_pickle=False\`, verifies SHA-256 for both weights and tokenizer, checks the exact tensor inventory, shapes, numeric types and finite values.
- Offline next-token pretraining from source-code files, deterministic file-level train/validation/test separation, gradient clipping, AdamW, validation-loss selection and held-out test-loss reporting.
- CPU inference/training and CUDA selection when a local CUDA-enabled PyTorch installation is available. No model-provider endpoint, API key, network request or remote inference path is used by this package.

PyTorch and NumPy are optional local tensor dependencies, not hosted AI services. They are installed only when the user selects the \`rvoid\` extra.

## Install

From the Reaper repository root:

\`\`\`sh
python -m pip install -e ".[rvoid]"
\`\`\`

## Train from a local code corpus

Use a directory containing source files that the operator has rights to use:

\`\`\`sh
python -m reaper.rvoid.train \\
  --data ./training-corpus \\
  --output ./artifacts/rvoid-code \\
  --steps 2000 \\
  --context-tokens 512 \\
  --vocab-size 1024
\`\`\`

The trainer reads bounded text files with recognized source/documentation extensions, skips common generated/vendor directories and files larger than 1 MB, and computes a content digest for the selected corpus. It does not download a dataset. The tokenizer is trained from the training partition only. The validation and held-out test partitions are not included in optimizer batches.

The checkpoint directory contains:

- \`model.json\` — architecture, file identities, cryptographic digests and training/evaluation metadata;
- \`tokenizer.json\` — byte-level BPE merge table and EOS identity;
- \`weights.npz\` — model tensors, stored without Python object deserialization.

## Generate code locally

\`\`\`sh
python -m reaper.rvoid \\
  --model ./artifacts/rvoid-code \\
  --prompt "Write a C17 bounded ring buffer with tests." \\
  --max-new-tokens 512 \\
  --temperature 0.2 \\
  --top-k 50 \\
  --top-p 0.95
\`\`\`

Use \`--device cpu\` to force CPU execution or \`--device cuda\` on a verified local CUDA runtime. The default chooses CUDA only when PyTorch reports it available.

## Verification

\`\`\`sh
python -m unittest tests.test_rvoid_runtime -v
\`\`\`

The tests cover tokenizer round trips, malformed tokenizer rejection, cached-vs-full-prefix attention equivalence, safe checkpoint round trips, digest failure and a local generation smoke test. Runtime tests requiring PyTorch/NumPy are skipped on minimal installations.

## Model and training claims

This code change ships **the model implementation and trainer, not trained weights**. The repository did not contain a verified trained checkpoint, tokenizer corpus artifact, or a training dataset. Creating a file with random initialization or a tiny synthetic corpus and calling it a general code model would be misleading.

The included trainer performs next-token pretraining. It does not claim instruction tuning, preference alignment, repository-level tool use, correctness guarantees or competitive coding benchmark results. A genuinely useful general-purpose code model requires a large, legally usable and deduplicated code corpus, adequate local compute, completed training, held-out evaluation and a published model card. Weights should be published as a versioned release artifact after those gates pass, rather than committed as an unverified binary to the source tree.

Online self-training and automatic replacement of active weights are not implemented. Each candidate is a separate checkpoint and must be evaluated before an operator promotes it.
