# Win32 Translation Fabric — Stage Alpha

This module is the shared language/runtime contract layer for the DAK Win32 compatibility workstream. It is implemented in Reaper's C17 native core and intentionally exposes stable identifiers suitable for the DAK native compatibility planner.

## Implemented in this slice

- Stable L0 intent IDs 1–24.
- A bounded seed catalog mapping common Win32 export names to L0 intents. DLL and symbol matching is ASCII case-insensitive.
- Deterministic provider selection. Candidates must cover every required intent; ranking is priority descending, then capability excess ascending, then provider name ascending.
- Bounded IGG dependency validation: up to 8,192 nodes and 65,536 edges; unknown edges, duplicate node IDs and cycles are rejected. Stable Kahn ordering uses the smallest ready node ID.
- Deterministic little-endian RIGG v1 graph encoding.
- Behavioral Pact resource checks for RAM, VRAM, open files, threads, CPU percentage, disk throughput and network egress.

## Wire format: RIGG v1

The 12-byte header is: ASCII magic `RIGG`, little-endian u16 version (1), little-endian u16 header size (12), little-endian u32 node count. Each node is encoded in topological order as u32 ID, u16 intent ID, u16 dependency count, then dependency IDs as u32 values. The encoder validates the graph before writing. The format is deterministic, but this version is **not signed** and must not be accepted as a trusted executable graph.

## Ownership boundary

Reaper owns the stable intent vocabulary, deterministic graph algorithms, serialization and host-independent Pact arithmetic. DAK owns PE inspection, host capability discovery, process/session lifecycle, sandbox creation, provider loading and enforcement against actual kernel resources. The two repositories must keep the intent IDs and RIGG wire layout in sync.

## Explicitly not implemented yet

This stage is not a Wine replacement and does not load or execute PE files. It does not provide PE parsing, a complete Windows SDK export catalog, Win32/NT thunk implementations, COM marshalling, GDI/Direct3D translation, registry hive virtualization, Ed25519 signing, eBPF/cgroup/LSM enforcement, process materialization, or a production IGG trust store. Unknown imports must fail closed at the caller. The catalog is a seed subset, not the claimed 48,291-entry catalog.

The DAK compatibility workbench continues to use its existing external Wine launch path. A DAK plan/inspection command can use this contract to display what is mapped and what remains unmapped without implying that an EXE is natively runnable.
