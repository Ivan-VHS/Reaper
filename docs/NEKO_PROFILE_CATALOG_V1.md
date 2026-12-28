# NEKO Profile Catalog v1

**Owner:** NEKO, within Reaper  
**Registry:** \`reaper/neko_profiles.v1.json\`  
**Schema:** \`schemas/neko-profile-registry.v1.schema.json\`  
**Runtime facade:** \`reaper/neko_profiles.py\`  
**Status:** validated catalog plus bounded reference-epoch orchestration; foreign language adapters remain catalog-only.

## 1. Consolidation

The former NEKA-27 workbook has been absorbed as a profile catalogue owned by NEKO. Its 63 module identities, exact vocabulary sets, source record counts and 14 language-adapter families remain available. The old independent CLI and public module namespace are removed; catalogue operations now live under \`reaper-neko catalog\`.

The source workbook filename and SHA-256 are kept as provenance metadata. They do not identify a separate language, runtime, compiler, package, extension namespace or executable subsystem.

## 2. Canonical Reaper contract

- Reaper source files remain \`.rpr\`. Existing semantic role tags such as \`code.neka.rpr\` continue to be interpreted by the source-composition layer as an ordered \`ne\` + \`ka\` code chain; this is not a separate NEKA runtime or program.
- The canonical language grammar and \`::\` flow operator are unchanged.
- \`~>\` remains workbook documentation metadata, not an executable Reaper operator.
- \`bind!\` remains catalogue metadata, not a keyword or executable statement.
- The catalogue never guesses aliases or changes the parser grammar.

## 3. Runtime and adapter boundaries

The bounded epoch facade composes the existing \`EpochArena\` and \`RuntimeTransaction\`. It stages JSON-compatible state, validates before commit and closes retained references on success or failure. It is a Python orchestration helper, not a native zero-copy allocator or a hard-real-time execution path.

The 14 foreign language families remain visible as \`catalog-only\`. They are not discovered, installed, loaded or executed. An adapter becomes executable only after a real implementation is registered with Reaper's existing polyglot bridge, capability checks, host verification and positive/negative conformance tests.

Illustrative ABI names, status strings, SLA values and arena measurements from the source workbook remain metadata, not claims of implemented functionality or performance.

## 4. Commands

\`\`\`sh
reaper-neko catalog validate
reaper-neko catalog list
reaper-neko catalog list --category language-adapter
reaper-neko catalog show flow --json
python -m unittest tests.test_neko_profiles
\`\`\`

The catalogue is an extension of NEKO, not a second language or file-composition engine.
