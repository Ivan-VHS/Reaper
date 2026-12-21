# Reaper Discourse Semantics v1

**Contract:** reaper.discourse/v1  
**Source module:** stdlib/discourse.rpr  
**Native boundary:** include/reaper/discourse.h and src/discourse.c  
**Status:** executable in the reference runtime; native C17 validates the boundary envelope and exposes operator metadata. Native evaluation/code generation for these operations is not claimed.

## 1. Purpose and language integration

Discourse Semantics v1 makes the seven operations from Protocol 404-M available as ordinary Reaper functions over a versioned immutable value. The operations compose through the existing Reaper pipeline operator **::**. No new reserved words or grammar productions are introduced.

The operations represent speech structure, applicability, revisions and bounded attention metadata. They do not synthesize audio, infer facts about a speaker, enforce legal authority, or grant filesystem, network or device effects.

Example:

    import "stdlib/discourse.rpr" as discourse

    make initial := discourse["create"]("memo-404", "The initial statement")
    make composed := initial
        :: discourse["facetator"]([
            ["wording", "form", "Inspect the wording."],
            ["impact", "consequence", "Inspect the consequences."]
        ])
        :: discourse["vetograph"]("suspensive", false, "Evidence is pending.", "")

Each operation receives the left pipeline value as its first argument. A successful operation returns a tagged result. The next operation accepts that result directly. A failed result is propagated unchanged, so a later operation cannot erase an earlier failure.

## 2. Operator set

| Reaper operator | Protocol 404-M function | Contract |
|---|---|---|
| facetator | Фасетатор | Splits a statement into separately identified views. |
| vetograph | Ветограф | Applies an explicit allow, veto, defer or redirect decision. |
| amendment_walk | Поправкоход | Applies ordered point revisions while preserving the original core and history. |
| preambulator | Преамбулятор | Stores principles separately from the concrete statement. |
| jurisdictioner | Юрисдикционер | Defines a domain and the topics admitted within it. |
| sublanding | Субпосадочник | Creates a local focus with a finite logical-step budget. |
| hum_regulator | Гул-регулятор | Stores an abstract background cadence profile; it does not emit sound. |

## 3. Versioned value model

A valid value is a twelve-slot list, in this exact order:

1. Magic tag DISCOURSE_V1.
2. Version number 1.
3. Stable message identifier.
4. Immutable original core text.
5. Current body text.
6. Facet records.
7. Route descriptor.
8. Ordered amendment history.
9. Preamble principles.
10. Jurisdiction descriptor.
11. Local landing descriptor.
12. Background cadence descriptor.

Successful calls return:

    ["DISCOURSE_RESULT_V1", true, discourse_value, "", ""]

Failures return:

    ["DISCOURSE_RESULT_V1", false, nothing, diagnostic_code, message]

The stable error code is suitable for programmatic handling. Human-readable message text may improve without changing the code or value shape.

## 4. Operation contracts

### 4.1 facetator

Input: a list of at most 64 records, each shaped as [facet_id, angle, observation]. Identifiers must be unique. The identifier is 1..64 characters, the angle 1..128 characters, and the observation 1..2048 characters. The list is kept separate from the original and current body.

### 4.2 vetograph

Signature: vetograph(input, mode, permitted, reason, alternate_route).

Modes:
- preliminary: a failed condition yields vetoed.
- suspensive: a failed condition yields deferred.
- deflect: a failed condition yields deflected and requires an explicit alternate route.

When permitted is true, the state is allowed. The condition must be Bool; the reason must be non-empty. An alternate route is retained only for a deflection. The route descriptor is [ROUTE_V1, mode, state, reason, alternate_route].

### 4.3 amendment_walk

Input is a non-empty ordered list of patches:

    ["AMEND_V1", expected_current_text, replacement_text, reason]

Each patch must name the exact current revision it expects. A stale patch fails before any partial result is returned. The original core is immutable. History is append-only, and the maximum history size is 32 records.

Each history record stores the previous text, replacement text and reason. The current body must equal the last revision in that history; with an empty history, it must equal the original core.

### 4.4 preambulator

Stores 1..16 unique principles of at most 512 characters each. Principles remain separate from the body, preventing a general preamble from silently replacing the concrete statement.

### 4.5 jurisdictioner and scope_check

Signature: jurisdictioner(input, domain, allowed_topics).

The domain is required. An explicit jurisdiction must contain 1..64 unique allowed-topic strings of at most 128 characters. An empty topic list is reserved for the default `general` domain only. `scope_check(input, topic)` returns a tagged check result. The default general jurisdiction permits any non-empty topic; an explicit jurisdiction admits only listed topics.

The operation expresses a program-level scope boundary. It does not claim statutory authority or decide a real legal question.

### 4.6 sublanding and sublanding_tick

sublanding(input, target, observation, step_budget) records one local focus. The budget is a whole number in 1..64 logical steps, not seconds or wall-clock time.

sublanding_tick(input) reduces the budget by one. When it reaches zero, target and observation are cleared. Calling it without an active landing returns RPR-DISC-0710.

### 4.7 hum_regulator

Signature: hum_regulator(input, mode, density, cadence).

Modes are off, steady and modulated. Active profiles use density and cadence integers in 1..100. off requires both values to be zero. The fields are descriptive discourse metadata only; no signal, sound or audio stream is generated.

## 5. Resource bounds and validation

The reference module validates the complete record before accepting it and after every public transformation.

| Resource | Maximum |
|---|---:|
| Message id | 64 characters |
| Core/current body | 4096 characters each |
| Facets | 64 |
| Amendment history | 32 |
| Preamble principles | 16 |
| Allowed topics | 64 |
| Local-focus lifetime | 64 logical steps |
| Veto reason | 512 characters |
| Facet observation | 2048 characters |
| Landing observation | 1024 characters |

All transformations are pure: they construct a new list and do not mutate the caller's value. Amendment sequencing is checked against the expected prior value. Duplicate facet ids and duplicate topic/principle values are rejected. An invalid result remains an invalid result through further pipeline operations.

## 6. Stable diagnostics

| Code | Failure |
|---|---|
| RPR-DISC-0001..0010 | Malformed record, unsupported version or invalid component descriptor |
| RPR-DISC-0101..0102 | Invalid message identity or body |
| RPR-DISC-0201 | Invalid or duplicate facets |
| RPR-DISC-0301..0305 | Invalid veto mode, condition, reason or deflection target |
| RPR-DISC-0401..0405 | Invalid patch list, stale patch or invalid replacement |
| RPR-DISC-0501 | Invalid preamble |
| RPR-DISC-0601..0602 | Invalid jurisdiction or empty explicit scope |
| RPR-DISC-0610 | Invalid scope-check topic |
| RPR-DISC-0701..0702 | Invalid local landing data or budget |
| RPR-DISC-0710 | No active local landing to advance |
| RPR-DISC-0801..0804 | Invalid background cadence profile |

## 7. Native boundary

The C17 API exposes a read-only operator registry and validates a borrowed, length-delimited envelope before native consumers accept it. It performs no allocation and retains no caller pointers. C fields are length-delimited UTF-8 byte spans; the validator checks strict UTF-8 validity and counts Unicode code points so its text limits match the Reaper reference semantics. It also checks ABI version, collection counts, route-state consistency, landing lifetime and cadence bounds.

The C17 layer does not evaluate the seven transformations. The Python reference runtime remains the executable compatibility implementation for this source-level module. Native compiler/VM parity requires its own lowering, effects, conformance and deterministic replay work before being advertised.

## 8. Conformance

tests/discourse_semantics.rpr exercises the Reaper-native operations. tests/test_discourse_semantics.py runs the fixture through the tree-walk interpreter and bytecode VM. tests/test_discourse.c validates the independent C17 boundary contract, including collection limits, route transitions, local-focus expiry and invalid descriptors.

The extension is additive. It does not modify the implemented-v1 grammar or the base Semantic Core v1 operator rules.
