# QI Mastery Technical Atlas v1

**Module:** frameworks/qi_mastery/atlas.rpr  
**Contract:** reaper.qi-mastery.atlas  
**Version:** 1.0.0  
**Catalogue:** 22 discipline families; 483 unique skill identifiers  
**Execution status:** Reaper reference-runtime catalogue and admission contracts

## Purpose

The atlas extends QI Mastery from seven core dimensions into a technical skill tree. Each skill belongs to a discipline family and inherits that family's core domain, practice complexity, reserve cost and effective-mastery threshold.

The atlas is a catalogue and gate, not a claim that every named technology has already been implemented as a compiler, kernel, network daemon, cloud provider integration or native backend. A skill can describe a study or integration capability while its real execution remains an explicitly qualified host/backend responsibility.

## Discipline families

| Family | Scope |
|---|---|
| compiler_frontend | Compiler pipeline, lexer, tokenizer, parser, AST, semantic analysis, symbol tables, types |
| middle_end_ir | IR generation, LLVM IR, bytecode, CFG, SSA, alias analysis and optimizations |
| native_backend_arch | Native code generation, x86/x86-64, ARM/AArch64, RISC-V, Wasm/WASI, assembler |
| linker_loader_formats | Linkers, ELF, PE, Mach-O, GOT/PLT, shared libraries and debug formats |
| runtime_vm_execution | Interpreter, VM, JIT, AOT, call stack, runtime and execution trace |
| optimization_cache_cpu | CPU/cache behavior, alignment, endianness, optimization and profile-guided work |
| memory_allocators | Memory management, GC, allocators, virtual memory, pages, mmap and safety invariants |
| kernel_os_processes | System calls, interrupts, modes, scheduler, processes, services and system tray/task manager |
| concurrency_async | Threads, coroutines, event loops, I/O multiplexing, synchronization and concurrency models |
| system_arrays_structures | Arrays, contiguous memory, slices, vectors, buffers, maps, trees, tries and graphs |
| desktop_system_surface | Desktop/system surfaces, notifications, resource monitor, client/server code and demos |
| network_transport_protocols | Network layers, TCP/UDP/QUIC, HTTP, TLS, WebSocket, gRPC and protocol data |
| web_application_runtime | CSR/SSR/SSG/ISR, hydration, SPA/PWA, workers, browser storage, DOM and JS runtimes |
| cloud_serverless_edge | Serverless, FaaS, IP-less edge, cloud functions, serverless compute and scale-to-zero |
| cloud_storage_consistency | Object storage, upload, backups, snapshots, replication, consistency, CAP, CDN and load balancing |
| infra_routing_mesh | Reverse proxies, API gateway, service mesh, routing, VPC, tunnels, Zero Trust and secrets |
| infra_iac_containers | IaC, Terraform/OpenTofu, configuration, containers, Docker/Podman and Kubernetes |
| quality_ci_observability | CI/CD, tests, fuzzing, SAST/DAST, profiling, tracing, logs, metrics and observability |
| reliability_delivery | SLA/SLO/SLI, fault tolerance, disaster recovery, chaos engineering, canary and blue-green delivery |
| architecture_messaging | Monoliths, microservices, EDA, message brokers, Kafka, RabbitMQ, NATS and Redis |
| versioning_governance_docs | Git, branches, merges, SemVer, licensing, reviews, system docs and API specifications |
| presentation_product_surface | Demos, presentations, staging demos, prototyping, MVP and developer experience |

The core score still consists of syntax, flow, semantics, contracts, verification, recovery and stewardship. The atlas maps specialist families onto one of these seven core dimensions; it does not silently add new weights or change the scoring contract.

## Family record

A family is stored as:

    [family_id, domain_index, complexity, base_cost, required_mastery, skill_ids]

- domain_index refers to the seven-domain order in QI Mastery.
- complexity and base_cost are each constrained to 1–5.
- required_mastery is constrained to 0–100.
- skill_ids are unique identifiers in the global catalogue.

The atlas validator rejects malformed family rows, duplicate family identifiers and duplicate skill identifiers.

## Admission contract

    qi_atlas_gate(profile, reserve, skill_id)

Admission checks, in order:

1. The seven-domain profile is valid.
2. The reserve is a finite in-range numeric value according to the current Reaper numeric contract.
3. The requested skill exists in the catalogue.
4. The mapped domain score meets the family's threshold.
5. The evidence-gated global mastery score meets the same threshold.
6. The reserve covers base_cost multiplied by complexity.

An admitted result returns the skill ID, family ID, mapped domain, threshold, exact cost and remaining reserve. A denial returns a stable reason such as profile-invalid, skill-not-found, discipline-threshold, evidence-mastery-threshold or reserve-insufficient. The gate does not run the underlying technology.

## API

- qi_atlas_families()
- qi_atlas_family_count()
- qi_atlas_skill_count()
- qi_atlas_family_valid(family)
- qi_atlas_valid()
- qi_atlas_find(skill_id)
- qi_atlas_family_skills(family_id)
- qi_atlas_skills_for_domain(domain_index)
- qi_atlas_gate(profile, reserve, skill_id)
- qi_atlas_report(profile)

## Current capability boundary

The catalogue covers the concepts requested in the associated technical roadmap: compiler frontend/middle-end/backend; IR, bytecode and native targets; VM/JIT/AOT; linkers and executable formats; CPU, memory and kernel topics; processes, concurrency and data structures; desktop/system surfaces; network and web runtimes; cloud, serverless, edge and infrastructure; CI/CD, quality, observability, reliability, architecture and API documentation.

Names of third-party technologies in the atlas are skill labels and compatibility topics, not bundled implementations or implied partnerships. Real provider calls, privileged host operations, IP/network exposure, persistent cloud storage and native machine-code execution remain behind explicit adapters and permission boundaries.

## Run

    python -m reaper --check frameworks/qi_mastery/atlas.rpr
    python -m reaper --check tests/qi_mastery_atlas_smoke.rpr
    python -m reaper tests/qi_mastery_atlas_smoke.rpr
    python -m reaper examples/qi_mastery_atlas_demo.rpr

Expected marker:

    REAPER_QI_MASTERY_ATLAS_V1:PASS
