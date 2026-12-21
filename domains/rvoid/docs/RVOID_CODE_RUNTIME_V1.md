# RVoid Code Runtime v1

**Owner:** Reaper / RVoid  
**Runtime module:** reaper/rvoid_runtime.py  
**Studio integration:** reaper/chat_assistant.py and reaper/chat_assistant_ui.py  
**CLI:** reaper-rvoid  
**Network:** none  
**Third-party dependencies:** none

## What is executable now

RVoid Code v1 is a real local, trainable source-token model and a deterministic intent classifier. The code model learns next-token transition counts with an eight-token backoff context. The intent model is a multinomial Naive Bayes classifier trained from internal task examples. Both run in-process using the Python standard library.

The lexical tokenizer preserves source whitespace and punctuation exactly, so a generated continuation can be concatenated to its original source prefix without a formatting reconstruction step.

This v1 implementation is a compact statistical language model, not a decoder-only Transformer. The existing Transformer contract under rvoid_model.rpr remains an architecture/admission contract. RVoid Code v1 does not claim transformer attention, gradient-based neural training, long-range reasoning or arbitrary specification-to-program synthesis.

## Reaper-native contract

The Reaper source-of-truth contract is domains/rvoid/stdlib/rvoid_code_runtime.rpr and its executable fixture is domains/rvoid/examples/rvoid_code_runtime.rpr. The contract owns model/tokenizer identity, supported runtime kind, context/vocabulary/corpus limits, local-only admission, bounded training plans and artifact-integrity admission. The Python runtime performs the actual local token model operations; the Reaper source contract owns the language-level metadata and admission rules.

Verify the fixture with:

~~~sh
python -m reaper --check domains/rvoid/examples/rvoid_code_runtime.rpr
python -m reaper domains/rvoid/examples/rvoid_code_runtime.rpr
~~~

Expected marker: REAPER_RVOID_CODE_RUNTIME:PASS.

## Runtime operations

- Tokenize/decode source text with lossless lexical boundaries.
- Train a bounded 8-token-context next-token model from local text or source files.
- Train the request intent classifier from internal examples and additional local training pairs.
- Infer a deterministic or seeded-sampling continuation from a supplied source prefix.
- Save and load model artifacts with schema, tokenizer identity, model metadata and SHA-256 integrity verification.
- Train from a user-selected project tree, excluding hidden/build/vendor directories, non-source files, symlinks, oversized files and source files matching the credential-like secret detector.
- Enforce corpus, document, file, vocabulary, context-state, prompt, output-token and artifact-size bounds.

The model is not allowed to execute generated text, run shell commands, modify project files or grant host capabilities.

The bundled seed model is created locally from Reaper-owned source examples when no user-trained artifact exists. The first Studio launch does not need a network connection or a pre-installed weight file; project-specific training remains an explicit user action.

## Train from Reaper Studio

1. Open Reaper Studio and choose a project folder.
2. Open **Инструменты → Reaper Chat**.
3. Choose **Обучить RVoid на проекте…**.
4. Confirm the selected local folder.
5. RVoid reads eligible UTF-8 source files locally, trains the model and saves the artifact in the current user's Reaper data directory.

The default artifact location is:

- Windows: %LOCALAPPDATA%/Reaper/RVoid/rvoid-code-v1.json
- Linux/macOS: $XDG_DATA_HOME/Reaper/RVoid/rvoid-code-v1.json, falling back to ~/.local/share/Reaper/RVoid/rvoid-code-v1.json

The local training action does not upload files or contact an external provider. It can skip credentials-like files, but the detector is heuristic; users should not train on a project containing secrets or material they do not want encoded into a local model artifact.

## CLI

Show model status:

~~~sh
reaper-rvoid info
~~~

Train on a selected local project tree:

~~~sh
reaper-rvoid train --root ./my-project
~~~

Continue a source file with the default local model:

~~~sh
reaper-rvoid complete --source ./src/module.rpr --max-tokens 128
~~~

The completion command prints only the newly generated continuation to stdout. It does not overwrite the source file.

## Artifact format and integrity

The JSON artifact contains the model schema and identifier, tokenizer schema, context order, training statistics, vocabulary, next-token transition tables and intent-classifier tables. The SHA-256 digest covers the canonical payload excluding the digest field itself. The loader checks the digest before accepting the model, then validates schema, array bounds, context widths, duplicate keys, vocabulary membership, positive transition counts and training statistics.

The digest detects accidental or untrusted modification; it is not a signature and does not authenticate who trained the model. The artifact is user-local and should be backed up and handled as derived project data.

## Generation and verification

Reaper Chat only offers a continuation when the user explicitly asks to continue code and source text is available. RVoid produces a bounded continuation; the Studio assistant joins it to the source prefix and runs the complete text through the canonical Reaper parser and TypeChecker. A rejected result is shown as a diagnostic, never inserted automatically.

Generated code is still probabilistic and can be wrong even if it parses and type-checks. The user must review, test and save it explicitly.

## Limits and next model milestone

The 8-token backoff model captures local lexical and short-range source patterns. It is not sufficient for robust project-scale reasoning or reliable natural-language-to-code generation. Larger RVoid Code requires a qualified tokenizer, a trained neural architecture, a tensor/attention runtime, weight/checkpoint loader, training pipeline with backpropagation, data provenance, independent code evaluations and safety regression gates. Those are not claimed implemented by v1.
