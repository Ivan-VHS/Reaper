# Reaper — architectural consolidation register migrated

**Status:** superseded as an active checklist.  
**Canonical architecture:** `.architecture/system-core.v1.json`  
**Human entrypoint:** `SYSTEM_CORE.md`  
**Validation:** `python tools/validate_system_core.py`

The former 100-entry register is retained in the canonical manifest as ten subsystem-owned requirement groups. Its requirement IDs, titles, acceptance criteria, applicability, original statuses and evidence references are preserved. The Reaper backend/runtime 66 requirements and 101 game-engine integration stages are also stored under their own owning modules.

The numbered consolidation document is no longer an independent roadmap, scorecard or authority for subsystem ownership. Migration does not promote a requirement's maturity: implementation requires the owning code, tests and verification evidence.

The previous register remains recoverable from Git history.
