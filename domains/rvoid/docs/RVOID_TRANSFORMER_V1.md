# RVoid Transformer v1

**Runtime:** \`reaper/rvoid_transformer.py\`  
**Studio integration:** \`reaper/chat_assistant.py\` and \`reaper/chat_assistant_ui.py\`  
**CLI:** \`reaper-rvoid-transformer\`  
**Model:** locally initialized decoder-only Transformer; no pretrained checkpoint is bundled  
**Network:** none

## What is implemented

RVoid Transformer v1 is an actual autoregressive decoder-only Transformer trained from the selected local Reaper corpus. It predicts the next byte and learns its weights with reverse-mode backpropagation and AdamW. This is not an n-gram lookup model and it does not call an external model.

The decoder includes causal grouped-query self-attention (GQA), rotary positional embeddings (RoPE), RMSNorm, SwiGLU feed-forward blocks, residual paths and tied input/output token embeddings. A UTF-8 byte-fallback tokenizer has 256 byte symbols plus reserved control tokens, so new identifiers and Unicode source text remain representable without retraining a fixed lexical vocabulary.

The optional NumPy backend accelerates local tensor operations when NumPy is already installed. The standard-library backend remains available when it is not. NumPy is not a hosted service, model provider or required project dependency. No model files are downloaded.

## Local training

1. Open the Reaper project in Studio.
2. Open **Инструменты → Reaper Chat**.
3. Choose **Обучить RVoid Transformer…** and confirm the selected project folder.
4. The trainer reads eligible UTF-8 files locally, skips excluded build/vendor directories, symlinks, oversized files and files matching the credentials heuristic, then performs next-byte training.
5. The trained weights are written atomically to the per-user checkpoint path.

By default the checkpoint is:

- Windows: \`%LOCALAPPDATA%/Reaper/RVoid/rvoid-transformer-v1.rvwt\`
- Linux/macOS: \`$XDG_DATA_HOME/Reaper/RVoid/rvoid-transformer-v1.rvwt\`, or \`~/.local/share/Reaper/RVoid/rvoid-transformer-v1.rvwt\`

The credential filter is heuristic, not a guarantee. Do not train on secrets, private keys, credentials or source material you do not want encoded in the model weights. The checkpoint remains local; it is never uploaded by the trainer.

## CLI

Show local checkpoint status:

\`\`\`sh
reaper-rvoid-transformer info
\`\`\`

Train on a selected local Reaper tree:

\`\`\`sh
reaper-rvoid-transformer train --root ./Reaper --steps 100
\`\`\`

Generate a complete source-unit candidate:

\`\`\`sh
reaper-rvoid-transformer generate --prompt "Создай модуль обработки списка" --max-tokens 4096
\`\`\`

The generation command writes text to stdout. It does not execute the generated program or overwrite project files.

## Training and architecture limits

The model is randomly initialized on first creation and becomes trained only after local corpus training. There are no bundled pretrained weights. The runtime reports architecture, dimensions, parameter count, training loss, validation loss, tensor backend and checkpoint digest. A lower loss on held-out windows is evidence that the weights learned byte distributions; it is not proof of semantic understanding or useful program synthesis.

A small model trained only on a repository is not expected to match a large pretrained code model. The generated program may be incomplete, incoherent or semantically wrong. Studio runs the candidate through the canonical Reaper Parser and TypeChecker before offering it for preview. Passing those checks does not prove algorithmic correctness; add tests and review the result before saving or running it.

For a better project model, enlarge and curate the local corpus, train with more steps, review validation loss and add high-quality task/program pairs. Do not interpret a checkpoint's existence as a quality guarantee.

## Checkpoint format

The \`.rvwt\` artifact stores a versioned JSON metadata header and little-endian float32 parameter arrays. The SHA-256 digest covers the full header and parameter payload. The loader validates the schema, tokenizer identity, architecture configuration, parameter manifest, payload lengths, training metadata, finite values and digest before enabling inference. Save uses a temporary file and atomic replacement.

## Offline boundary

The implementation has no HTTP client, socket, provider SDK, model downloader or remote inference path. It contains no external weights. The only training data source is the local directory explicitly selected by the user.
