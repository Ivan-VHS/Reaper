# VHS Runtime Mesh v1

VHS Runtime Mesh gives the repositories one common process-level execution contract.

- **Reaper** owns language policy, semantic admission and orchestration contracts.
- **Pytyliki** owns the native process host and bounded parallel-batch dispatcher.
- Each project declares its role in \`.vhs/runtime-mesh.v1.json\`.
- Each request must still select a verified adapter, a locally installed toolchain, a unique sandbox, explicit capabilities and resource budgets.

The first implementation exposes a finite batch API: up to 64 requests with a maximum of 16 concurrent host invocations. A repository should choose a lower local ceiling where its workload needs it.

## Always-online distinction

A persistent coordinator and long-running workers are not the same thing as finite parallel jobs. The current profile keeps automatic launch and automatic installation disabled. A service can be marked active only after its executable entry point, adapter, exact toolchain identity, sandbox profile, health/readiness contract, restart behavior and shutdown behavior have all been verified.

An empty \`verified_services\` array is intentional: it means that this repository has adopted the shared contract, not that it already has a verified always-on service. Do not infer runnable services from file extensions, a compiler catalogue or a successful parser check.

## Profile schema

Repository profiles follow [\`runtime-mesh-profile.v1.schema.json\`](../schemas/runtime-mesh-profile.v1.schema.json). The profile is deliberately additive and does not alter source-language grammars, public ABIs or project-specific build systems.
