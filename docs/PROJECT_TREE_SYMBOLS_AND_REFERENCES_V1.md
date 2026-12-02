# Project Tree, Symbol and Reference Model v1

**Contract:** vhs.project-tree-symbol-map.v1  
**Owner:** Reaper architecture; each repository owns its local inventory.  
**Status:** canonical model specified; automated complete inventory and compiler integration are not yet implemented.

## Separate hierarchies

A repository map keeps three related but distinct graphs:

1. **Directory hierarchy** — repository paths, directories, source files and artifacts.
2. **Symbol hierarchy** — modules, namespaces, types, functions, constants, fields and exported symbols.
3. **Reference graph** — typed links between files, symbols, schemas, contracts, ABIs, tests and artifacts.

A file path is not a symbol. A symbol is not a memory pointer. A declared dependency is not proof of runtime resolution.

## Node types

| Node family | Examples |
|---|---|
| Project | repository root, package |
| Directory | src/, include/, tests/, docs/, schemas/ |
| Source | .rpr, .c, .h, .cpp, .hpp |
| Contract | JSON schema, ABI, versioned descriptor |
| Test | unit, integration, conformance, fixture |
| Workflow | CI, release, audit |
| Asset | preset, sample, icon, UI material |
| Generated | build output, generated manifest |
| External | pinned toolchain or imported artifact |

Every node has a stable node_id, repository-relative canonical path, kind, role and parent. Paths use forward slashes, reject absolute paths, empty components, . and .., and must not create case-colliding aliases on case-insensitive targets.

## Identifier and pointer taxonomy

- project_id — repository identity;
- node_id — one path node;
- symbol_id — one declared source symbol;
- contract_id — schema or contract identity;
- reference_id — one typed graph edge;
- artifact_id — one content-addressed generated/imported artifact.

Persistent maps contain only logical references: repository paths, symbol, contract, schema, ABI or artifact references. Raw process pointers, kernel addresses, MMIO addresses or borrowed pointers are never serialized as project references.

A native pointer/handle is valid only inside its owning ABI and lifetime contract. It requires a separate ownership, generation, bounds and revocation rule; it is not interchangeable with node_id or symbol_id.

## Symbol and reference records

A symbol binds a qualified name to a source node, symbol kind, declared type, visibility and optional UTF-8 byte span. Names are normalized to NFC. Overload identity includes the canonical parameter/type signature. Byte offsets refer to original UTF-8 bytes, not display columns, and should survive AST, HIR, MIR, verified IR, SourceMap and diagnostics.

Reference edges are typed: imports, declares, implements, conforms_to, tests, generates, uses_abi, consumes_schema and links_artifact. Each edge has a state: declared, resolved, missing, ambiguous, blocked or unverified. A reference's presence does not prove runtime resolution.

## Repository ownership

| Repository | Primary tree domains | Authority |
|---|---|---|
| Reaper | language, compiler, selfhost, stdlib, frameworks, docs, schemas, tests | source symbols, semantic types, spans and compiler references |
| Pytyliki | C11 src/include, ABI, hardware descriptors, numeric/DSP modules, tests | native C types, ABI layout and explicit capabilities |
| VentuSample | offline renderer, DSP kernels, presets, plugin metadata, samples, tests | DSP/audio types and offline artifact references |
| OPlague | inspection tools, parsers, schemas, reports, fixtures | read-only evidence references; no driver mutation |

## Acceptance

A map can be called complete only when all in-scope nodes are enumerated, IDs are unique, parent links are acyclic, paths are canonical, source spans fit their file, and every reference has a resolution state. A generated inventory records its source commit and generator version. The JSON Schema is an envelope contract, not a repository crawler or a compiler symbol table.
