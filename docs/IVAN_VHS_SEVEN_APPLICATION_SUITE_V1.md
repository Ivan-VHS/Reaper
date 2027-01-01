# Ivan-VHS seven application suite

Reaper owns the cross-repository semantics and stable app identity for the Ivan-VHS seven-app suite. It does not host the application implementations.

The machine-readable authority is .architecture/application-suite.v1.json and its schema .architecture/application-suite.v1.schema.json. The portfolio spine references this contract as a source.

## Ownership

DAK owns Mora, native application discovery, app admission and the five native product workspaces plus Illidia. VentuSample owns Cockos Project Desk as an internal Workstation module. Cockos must not add a second audio or DSP stack. Reaper owns app identity, versioning and cross-repository semantics.

## Release discipline

The contract distinguishes implemented vertical slices from missing backend capabilities. The seven surfaces are not declared release-complete merely because a route or descriptor exists. The DAK and VentuSample PRs remain draft while build and CI evidence is pending. Release qualification requires schema validation, native build evidence, tests, accessibility review and host admission where applicable.
