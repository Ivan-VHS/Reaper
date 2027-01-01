# Reaper Pro Workbench — 50 VHS Agent tools

A modular VHS Agent MCP app/plugin built around the **Reaper** language and runtime contracts. The package exposes 50 focused tools for writing, planning, learning, data cleanup, developer workflows, privacy checks and architecture records.

## What is included

- 50 separate Reaper `.rpr` plugin descriptor modules in `plugins/`.
- `reaper_pro_workbench.rpr`, the canonical Reaper registry and execution-policy surface.
- `workbench_catalog.v1.json`, the versioned tool catalogue with per-tool input schemas.
- `workbench_tools.py`, deterministic local handlers for all 50 tools.
- `workbench_server.py`, a Streamable HTTP MCP adapter intended for VHS Agent custom app/plugin connections.
- Contract tests covering registry parity, data operations, planning logic, validation and secret redaction.

The Reaper source owns stable tool identity and policy. The current MCP transport uses the repository's Python reference runtime because the Reaper native AOT track does not claim MCP host parity. This boundary is deliberate and documented.

This file preserves the original archive's setup notes for reference. The active install instructions are in the sibling `README.md`; the archive's old public-bind instructions must not be followed as-is.
