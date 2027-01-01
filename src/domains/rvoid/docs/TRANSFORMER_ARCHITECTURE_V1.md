# RVoid Transformer Architecture v1

**Canonical contract:** \`domains/rvoid/stdlib/rvoid_model.rpr\`  
**Runtime:** \`reaper/rvoid/model.py\`  
**Fixture:** \`domains/rvoid/examples/rvoid_model.rpr\`  
**Status:** architecture contract plus local reference inference, KV cache, BPE tokenizer and safe checkpoint loader; no pretrained general-purpose RVoid weights are included.

## Architecture profile

RVoid v1 is a decoder-only Transformer with an explicit, tested profile:

- token embedding table;
- pre-normalization with RMSNorm;
- rotary positional embeddings (RoPE);
- grouped-query causal self-attention (GQA);
- SwiGLU feed-forward blocks;
- residual paths;
- tied or untied token output projection;
- FP32 reference execution;
- a tokenizer identity bound to the checkpoint artifact.

The first profile deliberately fixes RMSNorm, RoPE and SwiGLU rather than silently accepting configuration combinations that have not been implemented and tested.

## Reaper model descriptor

The 20-field descriptor is versioned as \`rvoid.transformer.v1\`:

| Index | Field | Contract |
|---:|---|---|
| 0 | schema | \`rvoid.transformer.v1\` |
| 1 | model_id | Stable model identity |
| 2 | vocab_size | 1,024–262,144 in the contract |
| 3 | context_tokens | 128–262,144 in the contract |
| 4 | hidden_size | 128–8,192 in the contract |
| 5 | layer_count | 1–128 in the contract |
| 6 | query_heads | 1–128; divides hidden size |
| 7 | kv_heads | 1–128; divides query heads |
| 8 | ffn_width | hidden size to 8× hidden size |
| 9 | dtype | f16, bf16 or f32 |
| 10–12 | normalization / position / MLP | rmsnorm / rope / swiglu in v1 |
| 13 | tokenizer_id | Stable tokenizer identity |
| 14 | tied_embeddings | Boolean |
| 15 | quantization | none, int8 or int4 |
| 16 | lifecycle | contract_only, validated, bound or disabled |
| 17 | artifact_ref | Opaque trusted model-store reference |
| 18 | artifact_sha256 | SHA-256 digest supplied by trusted artifact process |
| 19 | tokenizer_sha256 | SHA-256 digest supplied by trusted artifact process |

The local Python reference runtime currently caps its own context, hidden size, layer count and parameter count more tightly than the broad Reaper contract. That conservative limit is intentional. A future optimized backend can expand it after resource and numerical qualification.

## Parameter estimate

For hidden width (H), query-head count (A), KV-head count (K), head width (D=H/A), vocabulary (V), intermediate width (F), and layer count (L):

\[
P_{attn}=2H^2+2H(KD)
\]

\[
P_{mlp}=3HF,\qquad P_{norm}=2H
\]

\[
P_{total}=VH+P_{output}+H+L(P_{attn}+P_{mlp}+P_{norm})
\]

\`P_output\` is zero for tied embeddings and (VH) otherwise. The estimator is metadata arithmetic, not a proof of checkpoint tensor shapes or binary size. The checkpoint loader independently compares the actual tensor inventory against the instantiated model before accepting weights.

## Execution and artifact boundary

The Reaper contract functions validate descriptors, calculate parameter counts and admit requests. The local runtime performs tensor execution, causal masking, KV-cache updates and sampling. The checkpoint loader verifies SHA-256 identities and uses a non-executable NPZ tensor container with pickle loading disabled.

The runtime does not download artifacts, resolve external AI services, contain provider credentials or execute generated code. Generated source remains data until a separately authorized build/test workflow processes it.

## Fixture verification

\`\`\`sh
python -m reaper --check domains/rvoid/examples/rvoid_model.rpr
python -m reaper domains/rvoid/examples/rvoid_model.rpr
python -m reaper --engine vm domains/rvoid/examples/rvoid_model.rpr
python -m unittest tests.test_rvoid_runtime -v
\`\`\`

The Reaper fixture proves architecture metadata and admission behavior. The Python tests cover tokenizer round trips, safe checkpoint loading, cached-vs-full-prefix attention equivalence and a generation smoke test. They do not prove model quality or pretrained weight availability.
