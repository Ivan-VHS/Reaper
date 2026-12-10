# Q-baka — syntax federation for Reaper

**Subsystem:** Q-baka  
**Registry contract:** `reaper.qbaka.registry.v1`  
**Validation contract:** `reaper.qbaka.validation.v1`  
**Canonical grammar:** `reaper-core-v1`  
**Registry schema:** [qbaka.registry.v1.schema.json](../schemas/qbaka.registry.v1.schema.json)

Q-baka lets independently authored Reaper syntax profiles compose their vocabularies into one versioned surface profile. The composed profile is interpreted by the existing Reaper lexer, parser, semantic checks and runtime. It does not create a parallel language runtime.

## What Q-baka does

- **Mutual vocabulary expansion:** a profile can inherit aliases from several existing profiles (for example `ka` and `classic`) and add its own aliases.
- **Meaning preservation:** every alias maps to a token supported by the active Reaper parser. Conflicting inherited meanings and attempts to shadow reserved Reaper spellings are rejected.
- **Automatic profile selection:** installed profiles are loaded from the local Q-baka registry before Reaper resolves a syntax profile. The profile's file extension selects it without source guessing.
- **One interpretation path:** the lexer converts aliases to canonical token kinds; the normal Reaper parser builds the AST and the regular interpreter executes it.
- **Transactional registration:** manifests are validated before they are persisted and registered. The registry is written atomically; failed in-memory registration triggers a rollback.
- **No extension code execution:** registry entries are JSON data. Q-baka does not import Python modules, load shared libraries, run scripts or call a shell.

## Create a profile

A profile is a small JSON document:

```json
{
  "profile_id": "uk-classic",
  "version": "1.0.0",
  "extensions": [".qbk"],
  "extends": ["ka", "classic"],
  "keyword_aliases": {
    "створити": "make",
    "показати": "emit"
  },
  "description": "Ukrainian and classic vocabulary composed through Q-baka.",
  "locale": "uk",
  "unicode_identifiers": true
}
```

The parent profiles contribute their exact keyword aliases. Q-baka adds the declared aliases only when they do not conflict with inherited mappings or shadow a reserved Reaper spelling. The target of every new alias must be supported by the currently implemented Reaper parser; reserved-but-unimplemented token names are not accepted.

## Validate and install

```sh
reaper-qbaka --validate qbaka-profile.json
reaper-qbaka --install qbaka-profile.json
reaper-qbaka --list
```

The persisted registry follows [the Q-baka registry v1 JSON Schema](../schemas/qbaka.registry.v1.schema.json). The default registry is `~/.reaper/qbaka/registry.v1.json`. Set `REAPER_QBAKA_REGISTRY` to use a project- or environment-specific registry. A custom registry can also be selected with `--registry PATH` for Q-baka commands.

Installed profiles are available to the normal `reaper` command and Reaper APIs after startup. They receive the stable syntax ID `qbaka-<profile_id>`.

## Example

After installing the sample profile in `examples/qbaka/uk-classic.v1.json`, the following source can be saved as `hello.qbk`:

```text
створити результат := 40 + 2
показати результат
```

The profile can be validated and installed with the Q-baka CLI:

```sh
reaper-qbaka --validate examples/qbaka/uk-classic.v1.json
reaper-qbaka --install examples/qbaka/uk-classic.v1.json
reaper-qbaka --list
```

The lexer and parser route `.qbk` through the same canonical Reaper AST. The conformance test compares the composed source tree directly with its canonical Reaper equivalent. Q-baka does not ship a second interpreter or bypass the normal Reaper runtime.

The AST semantics are the same as the canonical Reaper source:

```rpr
make result := 40 + 2
emit result
```

## Compatibility rules

1. Q-baka v1 composes **surface keyword vocabularies**, not arbitrary grammar productions.
2. New aliases may target only keywords accepted by the current Reaper parser. They cannot shadow reserved Reaper spellings, invent runtime operations, AST node kinds, types, operators or effects.
3. Parent aliases with different canonical targets are a hard conflict.
4. Existing extensions cannot be reassigned.
5. Unicode aliases require `unicode_identifiers: true`.
6. Profile IDs, versions, alias counts, extension counts and registry size are bounded.
7. A syntax check validates source structure only; it never runs the program.
8. Adding a new grammatical construct requires a separately reviewed, versioned parser/AST adapter and conformance fixtures. Q-baka v1 deliberately does not execute extension-provided adapters.

## API

```python
from reaper.qbaka import QbakaEngine, QbakaProposal

proposal = QbakaProposal.from_mapping(manifest)
engine = QbakaEngine()
report = engine.validate(proposal)
if report["valid"]:
    engine.install(proposal)
```

`ensure_installed_profiles()` is called lazily by Reaper's syntax-profile resolver. The registry is data-only. Malformed entries are skipped and reported by `ensure_installed_profiles()`; they do not change the existing `.rpr` grammar.

## Non-goals of v1

Q-baka does not perform machine-learning-based grammar invention, arbitrary macro expansion, runtime code generation, implicit host-language imports, or automatic semantic changes. It provides a controlled negotiation layer for syntax vocabularies. Broader grammar evolution must pass the existing Semantic Core, AST, IR and conformance gates.
