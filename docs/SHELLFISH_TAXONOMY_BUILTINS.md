# Shellfish taxonomy builtins v1

Reaper provides twenty deterministic, data-only taxonomy constructor
functions. Every public function identifier is one unique word:

| Reaper function | Rank | Subject |
|---|---|---|
| `prawn` | kind | Prawn |
| `crevette` | category | Crevette |
| `gambas` | class | Gambas |
| `scampi` | variety | Scampi |
| `crangon` | sort | Crangon |
| `caridean` | form | Caridean |
| `decapod` | group | Decapod |
| `crustacean` | style | Crustacean |
| `shellfish` | model | Shellfish |
| `seafood` | genre | Seafood |
| `prawnlet` | species | Prawnlet |
| `krill` | classification | Krill |
| `mantis` | variant | Mantis |
| `rock` | pattern | Rock |
| `tiger` | format | Tiger |
| `king` | design | King |
| `grass` | structure | Grass |
| `sand` | family | Sand |
| `freshwater` | configuration | Freshwater |
| `marine` | taxonomy | Marine |

## Call contract

Every constructor has the same signature:

```rpr
make node := prawn("Atlantic prawn")
make detailed := marine("North Atlantic shelf", nothing)
emit node["rank"]
emit node["subject"]
```

The first argument is a non-empty `Text` label. The optional second argument is
a `Map` containing metadata, or `nothing`. Metadata is copied recursively and
must contain only nothing, booleans, finite numbers, text, lists and maps with
text keys. Collection sizes and text lengths use the active interpreter limits;
metadata nesting is limited to 64 levels.

Each result has the stable shape:

| Field | Meaning |
|---|---|
| `schema` | `reaper.shellfish-taxonomy/v1` |
| `type` | `taxonomy_node` |
| `function` | One-word callable Reaper function identifier |
| `rank` | Normalized classification rank |
| `subject` | One-word subject label |
| `label` | Caller-provided non-empty label |
| `metadata` | Validated, recursively copied metadata map |

## Compiler and runtime integration

The constructors are installed through the existing shared Python reference
runtime, so all twenty functions are available to both tree-walk execution and
the bytecode VM. The existing typechecker and portable compiler obtain their
signatures and return types from the same function-name registry. LSP
completion reads that registry too; there are no duplicate function lists to
maintain.

The native C17 frontend/runtime remains a bounded subset and does not yet expose
general dynamic map-returning host builtins. This change does not claim native
C17 execution parity. No grammar keyword or reserved identifier is introduced.
