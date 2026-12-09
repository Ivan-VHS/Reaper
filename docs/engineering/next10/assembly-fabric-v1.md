# NEXT-10: Reaper RV32I source assembler

## Known / Inferred / Unknown
- **Known:** Reaper already owned a typed RV32I assembler, linker and emulator. This branch adds RV32I integer encoding coverage, a bounded source frontend and matching emulator operations.
- **Inferred:** The flat-object ABI can support labels and PC-relative branch/jump relocations, but not local symbols, external imports or multiple sections.
- **Unknown:** C17 compiler/CTest results, exact relocation edge behavior at every signed range limit and cross-compiler portability remain unverified until CI completes.

## Ten-stage rolling horizon
| # | Stage / outcome | Dependency and reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect assembler, linker, emulator and build ownership | Starting repository state | Source/API/CMake inventory | Existing targets may be disconnected | High | Verified |
| 2 | Freeze RV32I scope and object ABI boundary | Stage 1 | Documented text/symbol/relocation constraints | ABI cannot represent data sections | High | Verified |
| 3 | Expand base-integer encoding and Zifencei FENCE.I | Stage 2 | Exact instruction-word vectors and invalid-operand tests | Encoding edge cases | Medium | In progress |
| 4 | Add bounded source parsing, labels, aliases and pseudo-ops | Stage 3 | Positive/negative parser tests and stable RASM-E diagnostics | Parser syntax is intentionally a subset | Medium | In progress |
| 5 | Bring bounded emulator behavior into encoding parity | Stage 3 | Loads/stores, shifts, comparisons, branches and stop-event tests | Unaligned access policy must stay explicit | Medium | In progress |
| 6 | Connect assembler/linker/emulator/RTL/formal targets in CMake | Stages 3–5 | Clean C17 configure/build and CTest discovery | Existing options may reveal unrelated blockers | Medium | Ready |
| 7 | Run strict compiler and sanitizer matrix | Stage 6 | GCC/Clang, CTest, ASan/UBSan results | Remote CI is the available verification path | Medium | Ready |
| 8 | Add boundary fixtures for relocation range, symbol collisions and maximum source | Stages 4–7 | Negative fixtures at exact limits | FNV symbol IDs require collision rejection | Medium | Predicted |
| 9 | Extend source format toward local symbols and multiple sections | Stages 4–8 | Versioned object ABI proposal and compatibility tests | Requires object ABI evolution | Low | Predicted |
| 10 | Review PR, publish evidence and refresh roadmap | Stages 6–9 | Green required checks and reviewed diff | Review or required check may block merge | Medium | Predicted |

## Current milestone
Implemented on branch feature/assembler-fabric-v1-20261209: RV32I encoder extensions, text parser, emulator parity work, CMake target wiring, focused tests and profile documentation. Build and runtime verification have not yet been observed. Main remains unchanged.
