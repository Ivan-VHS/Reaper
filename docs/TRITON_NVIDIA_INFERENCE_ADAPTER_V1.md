# Reaper Triton NVIDIA Inference Adapter v1

**Status:** implemented client slice; serving/deployment remains external and unverified.  
**Module:** reaper/triton_inference.py  
**Focused tests:** tests/test_triton_inference.py

## 1. Scope

This module is an optional synchronous client for Triton Inference Server's HTTP Generate extension. It is independent of Reaper's standard-library-only offline neural reference engine.

The adapter supports:

- server readiness: GET /v2/health/ready;
- model readiness: GET /v2/models/{model}[/versions/{version}]/ready;
- text generation: POST /v2/models/{model}[/versions/{version}]/generate;
- request correlation ID and validated model identity in the response;
- a small allowlist of scalar generation parameters.

The Triton Generate extension is documented as provisional by Triton. The adapter keeps that transport behind one Python module so the provider can be versioned or replaced without changing Reaper language semantics.

## 2. Explicit usage

~~~python
from reaper.triton_inference import TritonConfig, TritonGenerateClient

config = TritonConfig(
    server_url="https://triton.example.net",
    model_name="planner",
    model_version="1",
    timeout_seconds=30,
)

client = TritonGenerateClient(config)
if not client.server_ready() or not client.model_ready():
    raise RuntimeError("The configured Triton model is not ready")

result = client.generate(
    "Summarize the validated build evidence.",
    parameters={"temperature": 0.1, "max_tokens": 512},
)
print(result.text)
~~~

Construction performs validation only. It does not connect, probe a GPU, download a model, start Triton, create a TensorRT engine or invoke a tool. A caller explicitly chooses when to call server_ready, model_ready or generate.

A Triton model must implement the HTTP Generate extension and return its documented response shape. Ordinary Triton /infer models are not automatically compatible with this text client.

## 3. Configuration and bounds

| Setting | Default | Bound |
|---|---:|---:|
| Request timeout | 30 s | 0.1–300 s |
| Prompt | 32,768 characters | Configurable, up to 1,000,000 |
| Response | 1 MiB | Configurable, up to 16 MiB |
| Model name | Required | 1–128 safe identifier characters |
| Model version | Optional | 1–12 decimal digits |
| Output tokens | Model default | Optional request value 1–8,192 |

Allowed generation parameters are temperature (0–2), top_p (greater than zero through 1), top_k (0–1,000), max_tokens (1–8,192) and signed 32-bit seed. Unknown parameters and non-finite numbers are rejected.

Non-loopback endpoints require HTTPS. Embedded credentials, URL query strings and fragments are rejected. Redirects are disabled. An optional bearer token may be used with HTTPS or a loopback HTTP endpoint; token values are never included in raised error text. Local loopback HTTP supports local NIM/Triton development.

## 4. Errors and caller responsibilities

TritonInferenceError.code provides a stable failure class, including CONNECTION_FAILED, HTTP_ERROR, INVALID_JSON, INVALID_RESPONSE, MODEL_MISMATCH, MODEL_VERSION_MISMATCH, REQUEST_ID_MISMATCH and RESPONSE_TOO_LARGE.

The caller owns retries, cancellation, queue limits, checkpointing, data-export approvals, idempotency and fallback. This module does not retry automatically. It does not implement SSE streaming; generate_stream needs a separate bounded SSE parser that checks every event for embedded errors.

The adapter does not silently fall back to Reaper's CPU engine: general text generation and the local neural reference engine are not equivalent workloads. The caller must select a semantically compatible fallback and validate its result.

## 5. Test command

~~~sh
python -m unittest tests.test_triton_inference -v
~~~

Tests use an injected opener and do not require internet access, a running Triton process, a model download or an NVIDIA GPU. They cover request shape, endpoint paths, TLS policy, authorization header use, model identity, malformed responses, size/parameter bounds and sanitized connection errors.

The repository CI runs python -m unittest discover -s tests -v; the new tests are included automatically when that workflow runs.

## 6. Not claimed

This module does not install CUDA, cuDNN, TensorRT, TensorRT-LLM, Triton, NeMo or model weights. It does not prove that a server is deployed, the configured model is loaded, a GPU is visible, or inference meets a performance target. It is the client boundary required for a separately managed and qualified Triton deployment.
