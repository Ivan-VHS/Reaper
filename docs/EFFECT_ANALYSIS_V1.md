# Reaper effect analysis v1

**Status:** native C17 implementation with regression tests.

## Purpose

Infer and validate transitive effects before a function is admitted to a runtime or backend. Effect bits reuse the canonical ReaperSystemEffect values from the system runtime ABI. This module does not introduce a parallel effect vocabulary.

## Semantics

For each function, the analyzer computes the least fixed point:

    effects(function) = local_effects(function)
                      union effects(each_direct_callee)

The monotonic transfer function supports recursive call graphs. Limits are explicit: 1,024 functions and 8,192 call edges. Caller-owned arrays are used; the analyzer allocates no memory and executes no source code.

Declared effects are upper bounds. Every callee must resolve inside the submitted module. Unknown effect bits, duplicate IDs, invalid call ranges, missing required declarations and undeclared inferred effects are rejected. Denied effects take precedence over the allow set.

## Security boundary

The result is a semantic verification primitive, not a sandbox or an OS permission grant. Runtime operations still require the existing reaper_system_authorize check and a concrete host adapter. A source-level effect declaration never grants a syscall, device, firmware or DMA capability.

## Build and tests

CMake target: reaper_effect_analysis  
CTest: native-effect-analysis
