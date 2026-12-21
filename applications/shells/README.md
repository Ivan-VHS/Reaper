# Reaper application shell contracts

This folder defines the portable interaction policy shared by Reaper-owned applications.

- `core.rpr` registers shell component roles, navigation/window contracts, search/notification validation, reduced-motion policy and effect authorization.
- Each application owns its route table and capability names in its own `application_shell.rpr`.
- Reaper shell code describes what an application may request. The host still owns drawing, OS input, filesystem/network/process/device operations, persistence and privilege enforcement.
- The shell component catalogue covers application chrome, navigation, discovery, content, dialogs, feedback, accessibility, preferences and recovery. It does not claim that an application can configure the kernel or system services.
- All write/delete/export operations require an explicit confirmation flag and granted capability. Process, network, device and privileged effects are delegated to a separately verified host adapter; the portable shell denies them.

The current suite covers Omni, Pomni, LoLo, PePe, Hyper-kinetic Charge, Judo, Reaper Studio Experience, VHS Foundry and MEMENTO. These are policy/interaction contracts, not claims that the six desktop GUIs or their host adapters are complete.
