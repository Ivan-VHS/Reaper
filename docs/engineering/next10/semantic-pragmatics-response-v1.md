# NEXT-10 — Semantic pragmatics response analysis v1

**Task:** `semantic-pragmatics-response-v1`  
**Repository:** `Ivan-VHS/Reaper`  
**Primary workstream:** Domain & Integration Engineering  
**Primary language:** Reaper; C17 is the bounded native implementation anchor.  
**Branch:** `feature/semantic-pragmatics-response-v1`

## Outcome

Add an evidence-limited interpretation path for the Russian utterance pattern `спасибо, но (я) надеюсь, что нет`. The analyzer must report gratitude, contrast, hope and elliptical negation as lexical evidence, while leaving the antecedent of `нет` unresolved. It must not infer an actual refusal, explicit consent, emotion, motive or host command.

The signal is consumed by three deterministic application foundations:
- **LoLo:** do not treat the utterance as consent to send; request clarification.
- **Pomni:** do not create a task or reminder from a negative hope alone.
- **Omni:** do not dispatch a host action from a non-command utterance.

The native analyzer is a bounded recognizer. A production host/FFI adapter, conversation-history resolver, UI, persistence, network transport and live integration remain out of scope until their own contracts and evidence exist.

## Known / Inferred / Unknown

**Known**
- Reaper owns general application policy and Reaper-language product logic.
- The six application directories are foundations with deterministic domain functions and local demonstrations, not completed installable products.
- LoLo already has an explicit consent gate; Pomni has reminder/task rules; Omni has an explicit host-launch gate.
- The current Reaper build groups linguistic C services in `reaper_language_services_objects`.

**Inferred**
- The phrase is suitable as a negative-preference signal in a conversation workflow because it combines a gratitude marker, contrast marker, desiderative predicate and elliptical negative answer.
- The phrase alone cannot determine what proposition is being negated.

**Unknown**
- The preceding conversational proposition, tone, speaker intention, quotation status and whether the message is literal or ironic.
- Whether a native C-to-Reaper host adapter is enabled in a target application runtime. FFI remains opt-in and is not assumed here.
- Whether the current application smoke checks have been executed in the Reaper runtime.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Confirm ownership, app maturity and current contracts | Read router, local workstream map, app contracts, source, tests and CMake ownership | Ambiguous app target; use the three directly relevant foundations only | High | Verified by repository inspection |
| 2 | Add a bounded C17 UTF-8 recognizer | Versioned header/source; input limit, UTF-8 validation, Cyrillic case folding, token boundaries; C regression tests | Overmatching; require the complete lexical sequence and test near-misses | High | Implemented; execution evidence pending |
| 3 | Register native source and CTest target | Add source to core object group and a dedicated test target; CMake configure/build and CTest pass | Build graph mismatch; keep implementation in existing language-services group | High | Implemented; execution evidence pending |
| 4 | Add LoLo reply-permission decision | Negative hope maps to clarification, never implicit consent; explicit consent path preserves existing queue policy | False consent inference; fail closed and test explicit/implicit paths separately | High | Implemented; Reaper runtime checks pending |
| 5 | Add Pomni task-candidate decision | Negative hope alone does not create a task/reminder; explicit commitment may proceed to review | Overblocking legitimate tasks; retain explicit user confirmation path | High | Implemented; Reaper runtime checks pending |
| 6 | Add Omni message-action gate | No host action without an explicit command and capability grant | A semantic label could be mistaken for an action; keep command and capability inputs independent | High | Implemented; Reaper runtime checks pending |
| 7 | Verify malformed input, lexical boundaries and domain regressions | Run native pragmatics tests, full native suite and Reaper app smoke scenarios | Reaper runtime/CI may be unavailable in this execution context; report exact missing evidence | Medium | Ready |
| 8 | Add contextual resolution for quoted speech and the antecedent of `нет` | Versioned conversation-context contract and positive/negative/ambiguous fixtures | Context may be incomplete or private; retain unresolved state if evidence is absent | Medium | Predicted |
| 9 | Add multilingual and pragmatic variants | Separate language-specific recognizers/lexicons, preserve canonical Reaper policy, test paraphrase and negation scope | Translation drift and sarcasm; keep per-language confidence and no hidden-state claims | Medium | Predicted |
| 10 | Review adapter/UI integration and close evidence gaps | Explicit adapter contract, consent UX, source maps, audit and final CI evidence | FFI or host integration may remain disabled; deliver an adapter contract, not a fake runtime claim | Medium | Predicted |

## Execution notes

This forecast is a rolling plan, not a claim that all ten stages are complete. The current branch delivers stages 1–6 as source changes. Stages 7–10 require execution in the supported Reaper toolchain and later adapter/context work. No network send, persistent write, host action or background task is enabled by this change.

## Verification record

- Source inspection: complete for the touched application functions and CMake ownership.
- C compiler execution: pending in an environment with repository source materialized.
- Reaper parser/runtime execution: pending.
- Full repository CI: pending.
- GitHub language inventory endpoint: not exposed by the connected repository fetch action in this run; manifest language selection follows changed source paths and repository ownership policy.
