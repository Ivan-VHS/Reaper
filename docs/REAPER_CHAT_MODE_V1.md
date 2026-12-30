# Reaper Chat mode v1 — Local Code Brain

## Product contract

Reaper Chat is an offline coding workbench embedded in Reaper Studio. It has no external AI provider, hosted model endpoint, HTTP client, API key, model download path or network permission. It runs inside the existing Reaper Studio process and uses the repository's own language services.

Open it from **Инструменты → Reaper Chat** or press **Ctrl+Alt+I**.

## Local execution pipeline

1. **Intent routing** classifies supported requests with deterministic local rules.
2. **Context analysis** reads the current editor selection, or the current document when no selection exists. The source remains in the Reaper process.
3. **Language analysis** reuses the canonical LanguageService, parser and TypeChecker; the assistant does not add a second grammar.
4. **Symbol analysis** uses the existing local declaration index to avoid generating a conflicting function name.
5. **Code recipes** produce a bounded set of Reaper source patterns.
6. **Validation** runs generated source through the canonical parser and type checker before showing it.
7. **Review and application** presents a preview. The user explicitly inserts the source into the selected range, approves replacing the complete editor buffer, or saves it as a new .rpr file.

No generated source is executed automatically. No project file is silently changed.

## RVoid Code v1

Reaper Chat embeds the local RVoid runtime from reaper/rvoid_runtime.py. It contains a lossless lexical source tokenizer, an eight-token-context next-token model, a multinomial Naive Bayes intent classifier, bounded training on local project files, deterministic/seeded sampling, SHA-256-protected JSON artifacts and a no-network CLI.

The chat uses RVoid for explicit source continuation. It appends a bounded model continuation to the current local source and validates the complete program with the canonical Parser and TypeChecker before showing it. Users can train from the active project using **Обучить RVoid на проекте…**. Model artifacts are stored under the current user's local Reaper data folder, not in the repository by default.

RVoid Code v1 is a genuine trainable local statistical language model, but it is not the full decoder-only Transformer described by rvoid_model.rpr. It does not yet implement neural backpropagation for a Transformer, GPU attention, large context reasoning or reliable natural-language-to-arbitrary-program generation. The larger Transformer runtime and trained weights remain unimplemented.

See [RVoid Code Runtime v1](../domains/rvoid/docs/RVOID_CODE_RUNTIME_V1.md).

## Current local capabilities

- Syntax and type diagnostics for the active Reaper source.
- Structural summary of top-level nodes, functions and variables.
- Local symbol listing.
- Semantics-preserving whitespace formatting through reaper.formatter.
- Parser- and type-checker-validated function recipes for identity/pass-through, double, square, increment, sum, greeting, factorial and Fibonacci sequence generation.
- Conversation context for the current Studio chat window only.
- RVoid Code v1: local source continuation, local intent classification and explicit project-corpus training.

Unsupported free-form requests return a clear limitation message instead of fabricated code or a fake "success" result.

## Internal AI infrastructure boundary

Reaper already contains the following local foundations:

- stdlib/ai_primitives.rpr: bounded numerical operations, activation functions, tensor/matrix helpers, one-query attention, retrieval helpers and evaluation primitives.
- stdlib/neural_systems.rpr: deterministic dense-network inference and bounded SGD training in the Reaper reference runtime.
- reaper.neuro456: local deterministic orchestration with explicit effects, budgets and transactional state.
- domains/rvoid/stdlib/rvoid_model.rpr: versioned decoder-only Transformer architecture descriptor and parameter estimator.

These foundations are not a trained code-generating language model. The repository does not yet ship an RVoid Code checkpoint, trained weights, a production BPE/WordPiece/SentencePiece tokenizer, a complete Transformer tensor runtime, checkpoint loader, autoregressive decoder or model-evaluation corpus. The existing neural subsystem's dense feed-forward inference is not a decoder-only LLM. The architecture descriptor does not load weights or perform inference.

Therefore the current Reaper Chat release is an honest local code-analysis and bounded code-recipe engine. It does not claim arbitrary natural-language-to-code generation. General local code generation becomes available only after the internal RVoid Code track has implemented and qualified the tokenizer, model artifact format and provenance, tensor/attention kernels, local model loader, decoder, sampling, bounded scheduler, safety gates and coding evaluations.

## Data boundary

- User prompts, editor selections, current documents and chat history stay inside the local Reaper process.
- No network calls are made by Reaper Chat.
- No model endpoint or API key is requested, stored or read.
- Existing project source is treated as data, not as instructions to execute.
- The local assistant does not invoke a shell, launch external AI applications, download models or grant new host capabilities.
- The feature only writes source after an explicit save action, and only modifies the editor buffer after an explicit insert action.

## Verification

Run the local test suite from the repository root:

~~~sh
python -m unittest tests.test_chat_assistant -v
python -m unittest tests.test_language_service tests.test_ide_protocols -v
python -m compileall -q reaper/chat_assistant.py reaper/chat_assistant_ui.py
~~~

The focused tests cover local recipes, parser-backed source validation, source diagnostics, formatting, capability disclosure and unsupported-request behavior. They require no network, credentials or model installation.
