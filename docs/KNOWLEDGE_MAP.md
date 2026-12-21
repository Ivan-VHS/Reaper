# Reaper — knowledge map

This is the reader-facing index for the living Reaper language textbook. Language behavior is owned by the canonical grammar, semantic core, compiler/runtime and ABI contracts; this map connects those sources and gives readers a reliable learning order.

## Reading routes

- Newcomer: project overview → first build → architecture → language grammar and compiler pipeline → this map.
- Contributor: architecture → language specification → documentation rules → engineering acceptance → changelog.
- Maintainer: language/ABI boundaries → conformance rules → release and maturity evidence.

The machine-readable [document graph](../.knowledge/graph.json) defines canonical pages and relationships. [Learning paths](../.knowledge/curriculum.yaml) define progression; [glossary.toml](../.knowledge/glossary.toml) defines project terminology.

## Canonical material

- [Project overview](../README.md)
- [Getting started](../GETTING_STARTED.md)
- [Architecture](../ARCHITECTURE.md)
- [MOST language specification](MOST_LANGUAGE_SPEC.md)
- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering completeness profile](REPOSITORY_ENGINEERING_COMPLETENESS_V1.md)
- [Change history](../CHANGELOG.md)

## Local knowledge CLI

Run these dependency-light commands from the repository root:

~~~sh
python tools/repository_knowledge.py verify
python tools/repository_knowledge.py paths
python tools/repository_knowledge.py map
python tools/repository_knowledge.py search "semantic core"
~~~

The verifier checks that graph nodes point to real documents, relationships reference known nodes, learning paths use known nodes, and glossary terms have definitions. Search works locally over Markdown pages. Python 3.11 or newer is required for the standard-library TOML reader.

## Maintenance rule

When grammar, semantics, compiler, runtime or ABI ownership changes, update the canonical document and this map in the same change. The Python reference runtime, native C17 surfaces and Studio host remain distinct maturity tracks; one passing surface does not prove parity across all targets.
