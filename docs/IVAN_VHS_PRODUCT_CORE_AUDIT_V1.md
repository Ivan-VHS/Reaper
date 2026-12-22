# Ivan-VHS Product Core Audit v1

**Audit date:** 2026-12-22  
**Scope:** the ten repositories currently accessible to the linked GitHub account.  
**Selection:** 12–14 high-value domain modules per repository (129 total).

This audit extracts the subsystems that should become first-class capabilities of each repository's existing main application. It deliberately avoids creating duplicate applications. Each module record stores its observed repository status, source paths, product role and the next productization step.

## Portfolio selection

| Repository | Main application | Selected modules | Audit / implementation PR |
|---|---|---:|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Reaper Studio | 14 | [#1023](https://github.com/Ivan-VHS/Reaper/pull/1023) |
| [DAK](https://github.com/Ivan-VHS/DAK) | Mora Native Desktop | 14 | [#747](https://github.com/Ivan-VHS/DAK/pull/747) |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Pytyliki Workbench | 13 | [#681](https://github.com/Ivan-VHS/Pytyliki/pull/681) |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | OPlague Desktop Workbench | 12 | [#545](https://github.com/Ivan-VHS/OPlague/pull/545) |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | VentuSample Studio | 13 | [#525](https://github.com/Ivan-VHS/VentuSample/pull/525) |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Kaskad Workbench | 12 | [#430](https://github.com/Ivan-VHS/Kaskad/pull/430) |
| [Ynifed](https://github.com/Ivan-VHS/Ynifed) | Ynifed Workbench | 12 | [#185](https://github.com/Ivan-VHS/Ynifed/pull/185) |
| [MEMENTO](https://github.com/Ivan-VHS/MEMENTO) | MEMENTO Desktop | 13 | [#167](https://github.com/Ivan-VHS/MEMENTO/pull/167) |
| [SAM](https://github.com/Ivan-VHS/SAM) | Gatehouse Merge Control Center | 13 | [#130](https://github.com/Ivan-VHS/SAM/pull/130) |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | KUNGEN Digital Handbook | 13 | [#132](https://github.com/Ivan-VHS/Kungen/pull/132) |

## Machine-readable manifests

Every repository contains product-core/PRODUCT_CORE_AUDIT_V1.json on the corresponding feat/product-core-audit-v1 branch:

- [Reaper](https://github.com/Ivan-VHS/Reaper/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json)
- [DAK](https://github.com/Ivan-VHS/DAK/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json)
- [Pytyliki](https://github.com/Ivan-VHS/Pytyliki/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json)
- [OPlague](https://github.com/Ivan-VHS/OPlague/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json)
- [VentuSample](https://github.com/Ivan-VHS/VentuSample/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json)
- [Kaskad](https://github.com/Ivan-VHS/Kaskad/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json)
- [Ynifed](https://github.com/Ivan-VHS/Ynifed/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json)
- [MEMENTO](https://github.com/Ivan-VHS/MEMENTO/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json)
- [SAM](https://github.com/Ivan-VHS/SAM/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json)
- [Kungen](https://github.com/Ivan-VHS/Kungen/blob/feat/product-core-audit-v1/product-core/PRODUCT_CORE_AUDIT_V1.json)

## Productization rules

1. The existing main application remains the application boundary. Selected subsystems become integrated modules with shared domain APIs, persistence and lifecycle.
2. Catalog states primary, host, partial, tool and docs are observed repository states, not a promise of release readiness.
3. Every module needs a user-visible workflow, typed contract, meaningful writable application-owned state where applicable, diagnostics, tests, documentation and packaged delivery.
4. Read-only observation is permitted for external hardware/evidence; it does not make an entire application read-only.
5. Privileged operations, model execution, real-time audio and merge actions retain explicit capability boundaries.
6. A module is release-ready only after its declared build/test/conformance gates pass on the supported target.

## RVoid as the Reaper reference

RVoid is used as a reference for a domain-owned product family with distinct contracts for requests, provider routing, model descriptors and learning governance. The current repository explicitly distinguishes these contracts and fixtures from actual trained weights, tokenizer execution, tensor kernels, Transformer inference and training. Those runtime capabilities must be implemented and verified before being called complete.

## Delivery status

This PR portfolio captures **Phase 1: repository audit, module selection and application-level integration contracts**. The ten audit PRs are open and intentionally not merged. Runtime implementation and release qualification are the next phase; the manifests do not claim that the selected modules are already complete.
