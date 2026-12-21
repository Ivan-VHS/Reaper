# Unified structural contract builtin

Reaper exposes map_contract(action, value, ...) as one language-level entry
point for structural inspection and preflight operations.

Supported actions:

- capabilities: return the capability list for a known Reaper value kind
- supports: test one capability name
- has: test whether a map contains a field, including a field set to nothing
- probe: return a bounded missing-field report without throwing for missing fields
- require: enforce a required-field contract and return the original map
- adapt: return a new map with missing defaults added, without overwriting values
- inspect: return a bounded structural summary without exposing host internals

The runtime applies the interpreter's collection and text limits. The typechecker,
portable compiler and language-service completion all register the same builtin.
No grammar keyword or host attribute introspection is added.
