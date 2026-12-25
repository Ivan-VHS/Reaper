# Reaper governance domain frameworks v1

**Status:** executable domain catalog and dependency-reference validation; domain behavior remains specified only.  
**Source:** frameworks/governance.rpr  
**Unified discovery:** frameworks/catalog.rpr  
**Schema ID:** reaper.governance.frameworks.v1

## Purpose and integration

This domain set brings nineteen administrative, institutional and public-service concepts into Reaper's existing first-party framework system. It is not a new language, runtime, external framework suite or set of nineteen repositories.

The five architectural foundations remain authoritative for framework structure, target platform, execution environment, infrastructure and compiler architecture. The governance domain module adds domain vocabulary and component boundaries above those foundations. The existing workframe catalog remains a separate catalog of sixty frame/workframe kinds; those kinds are not reclassified as domain frameworks.

The unified catalog exposes twenty-four framework packages: five existing foundations and nineteen governance-domain entries. It also exposes the workframe-kind catalog through a separate accessor without mixing the two taxonomies.

## Canonical layers

| Layer ID | Responsibility |
|---|---|
| domain-foundation | Shared terms, authority, institutional structure, policy contracts and formal documents |
| governance-execution | Decision, responsibility, administrative workflow and execution |
| institutional-network | Institutional topology, typed events and explicit connectors |
| public-interface | Citizen-facing language and public-service communication |

## Domain framework catalog

Every entry is at the **specified** maturity. That means its identity, responsibility and dependency boundary are catalogued; it does not mean the public API or domain behavior is implemented.

| Name | GitHub-style slug | Stable ID | Layer | Responsibility |
|---|---|---|---|---|
| GovLex | govlex | governance.govlex.v1 | domain-foundation | Shared governance vocabulary and terms |
| GovProto | gov-proto | governance.govproto.v1 | domain-foundation | Versioned policy and procedure contracts |
| Auctor | auctor-core | governance.auctor.v1 | domain-foundation | Authority, roles, delegation and scope |
| Mandate | mandate | governance.mandate.v1 | governance-execution | Decisions, directives and provenance |
| Polity | polity | governance.polity.v1 | domain-foundation | Institutional and jurisdictional structure |
| StateLex | statelex | governance.statelex.v1 | domain-foundation | State-entity taxonomy and reference registries |
| Civis | civis | governance.civis.v1 | public-interface | Citizen-facing service models and notices |
| ExecWire | execwire | governance.execwire.v1 | governance-execution | Execution plans, tasks and completion evidence |
| CabinetKit | cabinet-kit | governance.cabinetkit.v1 | governance-execution | Cabinets, committees, agendas and sessions |
| Steward | steward | governance.steward.v1 | governance-execution | Decision ownership and accountability |
| Rebuild | rebuild | governance.rebuild.v1 | governance-execution | Administrative migration and modernization plans |
| CouncilBus | councilbus | governance.councilbus.v1 | institutional-network | Typed inter-institution event delivery |
| AdminCore | admin-core | governance.admincore.v1 | governance-execution | Shared administrative services and process context |
| CivicText | civic-text | governance.civictext.v1 | public-interface | Natural-language normalization and extraction candidates |
| Charter | charter | governance.charter.v1 | domain-foundation | Charters, regulations, clauses and amendments |
| ClerkWire | clerkwire | governance.clerkwire.v1 | governance-execution | Document routes and approval workflows |
| Concord | concord | governance.concord.v1 | governance-execution | Deliberation, quorum and collective decision records |
| StateGraph | stategraph | governance.stategraph.v1 | institutional-network | Institutional and process dependency graphs |
| CouncilLink | council-link | governance.councillink.v1 | institutional-network | Explicit endpoints, connectors and transport adapters |

## Contracts and API shape

The source catalog uses seven-field positional rows:

1. stable versioned ID;
2. lowercase repository/package slug;
3. display name;
4. layer ID;
5. responsibility statement;
6. maturity;
7. dependency IDs.

The unified registry normalizes entries to eight fields by adding a specification path. Positional rows are retained because current Reaper source examples use the existing list-based record convention. A future typed-record migration must be versioned and preserve the current interface during transition.

The public Reaper module exposes:

- governance_layers()
- governance_frameworks()
- governance_find_framework(identifier)
- governance_framework_ids()
- governance_frameworks_by_layer(layer_id)
- governance_validate_catalog()
- framework_registry_catalog()
- framework_registry_find(identifier)
- framework_registry_ids()
- framework_registry_by_layer(layer_id)
- framework_registry_foundations()
- framework_registry_governance()
- framework_registry_workframe_kinds()
- framework_registry_validate()

Registry validation checks row shape, unique IDs and slugs, valid layer references, valid dependency references and the existing catalog's own validation result. It does not yet perform dependency-cycle analysis or instantiate framework implementations.

## Ownership boundaries

- GovLex and StateLex own different vocabularies: shared domain terminology versus entity classifications and registries.
- GovProto describes policy/procedure contracts; Charter models formal documents; Mandate records a decision or directive; Auctor defines the authority and scope that may issue it.
- Concord models deliberation; CabinetKit models the institutional session and committee context; Mandate records the resulting approved decision.
- ExecWire handles execution plans; ClerkWire handles document routing and workflow hand-offs.
- CouncilBus provides typed event-delivery contracts. CouncilLink owns explicit institution endpoints and transport adapters. Neither grants ambient network access.
- CivicText may normalize text and produce candidate entities or intents. Civis exposes public-service models. Neither makes legally binding decisions or approves a request autonomously.
- StateGraph describes institutional/process relationships; it does not start services or grant permissions.
- Rebuild produces migration plans and reports. It does not mutate repositories or external state without a separately authorized adapter.

## Safety, privacy and legal boundaries

These modules are neutral software abstractions, not legal advice, a source of government authority, or a replacement for statutory procedures. A framework declaration cannot confer real-world powers. Decision records must preserve provenance, applicable authority, versioned rules and human approval where required by the governing process.

Personal data should be minimized, purpose-bound and kept outside shared catalogs. File, database, clock, process and network effects remain explicit and capability-gated. Public-facing language extraction is advisory until validated by a responsible human or an independently authorized system.

## Verification

The Reaper-native fixture examples/framework_registry.rpr checks:

- twenty-four unified framework entries;
- preservation of the five foundational entries;
- all nineteen governance-domain entries;
- separation of the sixty workframe kinds;
- registry validation, lookup and public-interface grouping.

CI runs the fixture with the existing Reaper interpreter. The fixture verifies catalog contracts only; it does not claim that all nineteen domain APIs or workflows are implemented.
