# Shellfish taxonomy builtins v1

Reaper adds twenty deterministic, data-only constructor functions for building
structured classification nodes. The public identifiers use snake_case because
Reaper source identifiers are single ASCII identifiers; the display descriptors
preserve the supplied human-readable names.

## Call contract

Every constructor has the same signature:

```rpr
make node := novel_kinds_prawn("Atlantic prawn")
make detailed := next_generation_taxonomies_marine_crustacean(
    "North Atlantic shelf",
    nothing
)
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
| `function` | Callable Reaper function identifier |
| `rank` | Normalized classification rank |
| `descriptor` | Original display descriptor |
| `subject` | Fixed subject label from the requested name |
| `label` | Caller-provided non-empty label |
| `metadata` | Validated, recursively copied metadata map |

## Function catalogue

| Reaper function | Descriptor | Subject | Rank |
|---|---|---|---|
| `novel_kinds_prawn` | Novel Kinds | Prawn | kind |
| `fresh_categories_crevette` | Fresh Categories | Crevette | category |
| `recent_classes_gambas` | Recent Classes | Gambas | class |
| `modern_varieties_scampi` | Modern Varieties | Scampi | variety |
| `latest_sorts_crangon` | Latest Sorts | Crangon | sort |
| `unused_forms_caridean` | Unused Forms | Caridean | form |
| `original_groups_decapod` | Original Groups | Decapod | group |
| `innovative_styles_crustacean` | Innovative Styles | Crustacean | style |
| `unprecedented_models_shellfish` | Unprecedented Models | Shellfish | model |
| `contemporary_genres_seafood` | Contemporary Genres | Seafood | genre |
| `current_species_prawnlet` | Current Species | Prawnlet | species |
| `unreleased_classifications_krill` | Unreleased Classifications | Krill | classification |
| `unfamiliar_variants_mantis_shrimp` | Unfamiliar Variants | Mantis Shrimp | variant |
| `unseen_patterns_rock_shrimp` | Unseen Patterns | Rock Shrimp | pattern |
| `brand_new_formats_tiger_prawn` | Brand-New Formats | Tiger Prawn | format |
| `cutting_edge_designs_king_prawn` | Cutting-Edge Designs | King Prawn | design |
| `revolutionary_structures_grass_shrimp` | Revolutionary Structures | Grass Shrimp | structure |
| `updated_families_sand_shrimp` | Updated Families | Sand Shrimp | family |
| `newly_created_configurations_freshwater_prawn` | Newly-Created Configurations | Freshwater Prawn | configuration |
| `next_generation_taxonomies_marine_crustacean` | Next-Generation Taxonomies | Marine Crustacean | taxonomy |

## Compiler and runtime integration

The constructors are registered by the shared Python reference runtime and are
therefore available to both tree-walk execution and the bytecode VM. The
typechecker and portable compiler validate argument counts/types and infer a
`Map` result. LSP completion advertises all twenty names.

The native C17 frontend/runtime remains a bounded subset and does not yet expose
general dynamic map-returning host builtins. This change does not claim native
C17 execution parity. No grammar keyword or reserved identifier is introduced.
