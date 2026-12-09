# NervaFind integration profile — Reaper

**Profile version:** 1  
**Integration state:** repository-side search guidance; no runtime adapter  
**Product boundary:** NervaFind is an independent local search application, not a Reaper compiler, runtime, IDE or language service.

## Purpose

Make Reaper source, language contracts, conformance material and project files discoverable through one local index. The NervaFind product specification explicitly includes REAPER (`.rpr`) among its initial text formats; the integration must treat these files as data and must not execute or compile them.

## Recommended index scope

- `src/` and `include/` — compiler, runtime and public API sources.
- `reaper/`, `stdlib/` and `language/` — language implementation and library material.
- `docs/` — grammar, semantic, ABI, backend and architecture contracts.
- `tests/`, `conformance/` and `examples/` — fixtures and reproducible examples.
- User-selected project folders containing `.rpr` files.

Enable content indexing for the supported source/document formats and `.rpr` only when the NervaFind build has the corresponding plain-text format registration. Keep binary build outputs out of the content pipeline.

## Useful queries

```text
ext:rpr content:""
ext:rpr content:"policy"
ext:c content:"typed_ir"
path:"include/reaper" content:""
path:"docs" content:"deterministic"
name:lexer ext:c
```

## Safety and correctness

- Search is static inspection. It must not compile a project, invoke the Reaper runtime, execute a script, evaluate embedded actions or resolve external dependencies.
- A match inside an `.rpr` project is a text match, not proof that a referenced symbol or contract is implemented.
- Preserve exact Unicode paths and source spans in displayed results. Do not normalize identifiers in a way that changes their meaning.
- Exclude generated compiler outputs, build directories, caches, temporary files and vendored dependencies unless the operator deliberately selects them.
- Mark indexed content stale after a file changes; do not present an old snippet as the current source.

## Dependency rule

Reaper does not depend on NervaFind libraries, services or APIs. The integration is satisfied by NervaFind's native filesystem inventory and bounded text extraction. A future deterministic search workflow may be described separately, but it must not become part of compiler or runtime semantics.
