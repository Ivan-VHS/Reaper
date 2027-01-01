> **Authority:** This is a subordinate product scope and acceptance specification. Portfolio priority and progress are governed by RPR-012 in the [sovereign roadmap](../SOVEREIGN-ROADMAP.md). No line-count quotas, filler or duplicated scaffolding may be used as acceptance evidence.

# Reaper Application Suite — Product Scope and Acceptance Specification

**Implementation language:** Reaper (.rpr).  
**Target:** six independently testable, maintainable applications with clear domain boundaries and versioned contracts. Source-line count is not a quality or completion metric.  
**Current state:** foundation increment with domain functions, demonstration entry points and smoke scenarios.  
**Completion:** not claimed.

Module allocations below describe capability boundaries only. Completion means tested behavior, integration evidence and user-facing value—not source volume.

## Omni

Unified DAK workspace, product registry, service health and explicit action routing.

| Module | Planned lines |
|---|---:|
| Registry and lifecycle | capability slice |
| Workspace state and navigation | capability slice |
| Service health and routing | capability slice |
| Capabilities and permissions | capability slice |
| Event orchestration | capability slice |
| Resource monitoring | capability slice |
| Recovery and snapshots | capability slice |
| Localization and preferences | capability slice |
| Audit and diagnostics | capability slice |
| DOM and DAK host adapters | capability slice |
| **Total** | **20,000** |

## Pomni

Local-first notes, tasks, reminders, calendar planning and personal knowledge.

**Focused experience — MEMENTO.** MEMENTO adds a responsive offline-first living-sticker PWA over the Pomni notes/task domain. Pomni retains ownership of the general note and task model; MEMENTO owns the sticker lifecycle, multi-prerequisite activation and attention-aware return policy. Its current release is a browser experience, not the pending native DAK shell. See [`applications/memento/README.md`](memento/README.md) and its versioned [`application.contract.json`](memento/application.contract.json).

| Module | Planned lines |
|---|---:|
| Notes and document model | capability slice |
| Tasks and dependencies | capability slice |
| Reminder policies | capability slice |
| Calendar and planning | capability slice |
| Knowledge graph and backlinks | capability slice |
| Local search | capability slice |
| Tags and collections | capability slice |
| Offline sync and conflict handling | capability slice |
| Import, export and backup | capability slice |
| Localization and accessibility | capability slice |
| **Total** | **20,000** |

## LoLo

Local communication, contact profiles, consent-aware drafts and bounded outbound queue.

| Module | Planned lines |
|---|---:|
| Contacts and local identities | capability slice |
| Conversation and thread model | capability slice |
| Composer and draft lifecycle | capability slice |
| Bounded local outbox | capability slice |
| Local sharing and handoff | capability slice |
| Transport adapter contracts | capability slice |
| Search and archive | capability slice |
| Attachment metadata and limits | capability slice |
| Privacy and consent policies | capability slice |
| Localization and observability | capability slice |
| **Total** | **20,000** |

## PePe

Metadata-first organization of files, collections and digital assets.

| Module | Planned lines |
|---|---:|
| Asset and metadata model | capability slice |
| Collections and tags | capability slice |
| Import and indexing contracts | capability slice |
| Metadata extraction | capability slice |
| Duplicate detection | capability slice |
| Search and filters | capability slice |
| Preview adapter contracts | capability slice |
| Safe move and delete planning | capability slice |
| Backup and export | capability slice |
| Localization and audit history | capability slice |
| **Total** | **20,000** |

## Hyper-kinetic Charge

Telemetry interpretation, guarded recommendations and saved user-owned performance profiles, benchmark history and settings. Host sensor readings remain read-only inputs.

| Module | Planned lines |
|---|---:|
| Telemetry contracts and sensor registry | capability slice |
| Sensor validation | capability slice |
| CPU and memory load models | capability slice |
| Power profiles | capability slice |
| Thermal guards | capability slice |
| Battery planning | capability slice |
| CPU/GPU recommendations | capability slice |
| Scheduler hints | capability slice |
| Benchmark history | capability slice |
| Safety gates and regression coverage | capability slice |
| **Total** | **20,000** |

## Judo

Permission review, trust policy, security posture reporting and remediation planning.

| Module | Planned lines |
|---|---:|
| Permission registry | capability slice |
| Application trust and identity | capability slice |
| Static configuration audit | capability slice |
| Trust policy and provenance | capability slice |
| Isolation profiles | capability slice |
| Risk scoring | capability slice |
| Incident timeline | capability slice |
| Recovery checklists | capability slice |
| Audit report and export | capability slice |
| Localization and accessibility | capability slice |
| **Total** | **20,000** |

## Common delivery gates

1. Reaper parser, type-checker and source-map validation for every .rpr file.
2. Positive, negative, boundary and property-oriented tests for domain and policy behavior.
3. Versioned DOM contracts for lifecycle, tasks, resources, messaging, reactive state, recovery and diagnostics.
4. Native DAK host adapters with least-privilege capability grants and deterministic failure behavior.
5. Native UI, EN/RU/UK localization, accessibility and reduced-motion behavior.
6. Resource limits, fault injection, offline recovery and security tests.
7. CI evidence on supported Intel/AMD x86-64 targets before maturity is raised.

Every application must provide persistent writable workflows for its own useful data; `read-only` may describe only an individual operation or input, never the application as a product. Missing write adapters remain explicit implementation gaps.

Line count is a sizing target, not a quality metric by itself. New code must represent implemented behavior, tests, contracts or documented evidence. Generated filler and duplicated boilerplate do not count toward the target. Hardware controls, writes, deletion, networking and privilege changes remain unavailable until their adapters and approval paths exist.
