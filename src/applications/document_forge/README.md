# Document Forge

A Reaper-native contract layer for traceable document-to-application work. It records document identity, repository/path ownership, application and function IDs, maturity, and verification evidence.

Maturity is explicit: `mapped` means requirements are assigned; `implemented` means source exists; `verified` requires evidence references; `blocked` records a concrete blocker. The registry never executes arbitrary prose and never upgrades status merely because a function is declared.

`domain.rpr` contains deterministic contract operations. `checks.rpr` contains smoke scenarios; these have not been executed in this change. Product-specific functions remain in their owning repositories and are added only after reading the source document and existing contracts.
