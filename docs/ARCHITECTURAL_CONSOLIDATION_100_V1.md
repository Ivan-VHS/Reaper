# Reaper — architectural register migrated to System Core v1

**Status:** superseded as an active checklist.  
**Canonical architecture:** `.architecture/system-core.v1.json`  
**Human entrypoint:** `SYSTEM_CORE.md`  
**Validation:** `python tools/validate_system_core.py`

The former 100-entry register has been decomposed into ten functional requirement groups and attached to the owning modules in the canonical system-core manifest. All 100 requirement IDs, titles, acceptance criteria, applicability labels, source statuses, evidence references, analogues and next actions are retained there.

The numbered register is no longer an independent roadmap, scorecard or source of subsystem ownership. A requirement is not considered implemented merely because it has been migrated: its original maturity/status remains intact, and implementation claims require code plus the owning tests and verification evidence.

Use the system-core dependency graph to determine module ownership, integration order and lifecycle. Add future capabilities directly to the appropriate subsystem with a versioned contract, explicit dependency and executable verification.

The previous register remains recoverable from Git history.
