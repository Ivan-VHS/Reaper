# DABI64 Process ABI v1

**Status:** transport-neutral 160-byte x86-64 process-frame contract and validators implemented in Reaper. DAK's integration branch adds a single-shot Ring 3 bootstrap using INT 0x80/iretq; exact-head BIOS/UEFI QEMU qualification is pending. General process switching, preemption and kernel-enforced multi-process isolation remain incomplete.

## Purpose and boundary

DABI64 Process ABI v1 defines a transport-neutral, kernel-owned snapshot of x86-64 user process state. Architecture-specific entry stubs convert their hardware state into this canonical 160-byte frame. The snapshot is not supplied by user memory and contains no user-provided capability mask, PID, kernel pointer or authority token.

Reaper's System Runtime operation catalogue supplies stable operation IDs and capability requirements. The console output operation is `console.write` (ID `0xB001`), gated by `REAPER_SYSTEM_CAP_CONSOLE_WRITE`; process termination remains `process.exit` (ID `0x1004`), gated by `REAPER_SYSTEM_CAP_PROCESS_CONTROL`. These IDs are resolved through the same append-only registry in both Reaper and the DAK vendored ABI. The kernel derives process identity, address-space ownership, handle tables and capability grants from trusted task state, then dispatches only an operation admitted by the current process.

## Register convention and architecture transports

The canonical frame below is independent of the instruction used to enter the kernel. DABI64 v1 currently defines these two transport profiles separately:

### Interrupt-gate transport (the current Duck bootstrap)

- User code invokes the DPL3 IDT vector 0x80 with INT.
- The CPU pushes the privilege-return frame: RIP, CS, RFLAGS, RSP and SS.
- The assembly stub saves the general registers and converts this hardware layout into the canonical DABI64 frame.
- The dispatcher returns through IRETQ using the validated hardware frame.
- The current Duck first-process bootstrap uses this profile. Interrupts remain disabled in that single-shot smoke process until a qualified timer/IRQ path exists.

### SYSCALL transport (a separate future adapter)

- RAX: Reaper System operation ID.
- RDI, RSI, RDX, R10, R8, R9: six 64-bit arguments, in that order.
- SYSCALL overwrites RCX with the return RIP and R11 with user RFLAGS; original caller values in those registers are volatile.
- The entry adapter must save user RSP before switching to a trusted per-CPU kernel stack. A configured GS/per-CPU entry protocol, STAR/LSTAR/FMASK setup and a safe SWAPGS policy are required before enabling this transport.
- The return adapter validates the canonical state and uses SYSRETQ only when its selector and address preconditions are met; otherwise it must use a safe IRETQ path.

Both transports put the operation ID in canonical RAX and return the result/status in RAX. An architecture adapter must not pretend that an INT hardware frame and a SYSCALL register frame have the same physical stack layout. The kernel must not call C or dereference user pointers until it has saved all volatile state and switched to a trusted kernel stack.

## Kernel-owned frame v1

The C representation is exactly 160 bytes:

| Offset | Width | Field |
|---:|---:|---|
| 0 | 8 | R15 |
| 8 | 8 | R14 |
| 16 | 8 | R13 |
| 24 | 8 | R12 |
| 32 | 8 | R11 |
| 40 | 8 | R10 |
| 48 | 8 | R9 |
| 56 | 8 | R8 |
| 64 | 8 | RDI |
| 72 | 8 | RSI |
| 80 | 8 | RBP |
| 88 | 8 | RDX |
| 96 | 8 | RCX |
| 104 | 8 | RBX |
| 112 | 8 | RAX / operation |
| 120 | 8 | user RIP |
| 128 | 8 | user RFLAGS |
| 136 | 8 | user RSP |
| 144 | 8 | user CS |
| 152 | 8 | user SS |

v1 uses fixed user selectors CS=0x23 and SS=0x1b. User RIP and RSP must lie in the lower canonical half; RSP must be 8-byte aligned. An entry may occur with RSP at 8 modulo 16 under the ordinary x86-64 function-entry convention, so the kernel must not impose a 16-byte boundary here. RFLAGS bit 1 must be set; IOPL, NT and VM must remain clear. A particular bootstrap profile may enforce stricter IF policy while interrupt routing is unavailable.

## User memory

The lower user address space is the half-open interval [0, 0x0000800000000000). A buffer is range-valid only when addition does not overflow and the complete byte range stays inside this interval. This arithmetic check does not prove that a page is mapped, readable or writable.

Every syscall operation must validate its own argument lengths, access direction, quotas and object ownership. The kernel must copy untrusted input into kernel-owned memory or pin and validate pages before asynchronous use. Never trust a user pointer merely because it lies in the user range.

## Implementation gates

1. DAK provides an owned GDT/TSS, trusted kernel stack and user-return path.
2. The INT 0x80/IRETQ bootstrap path preserves the hardware frame and passes a Ring 3 write/exit smoke test.
3. A separate SYSCALL/SYSRET adapter is implemented only after per-CPU entry-stack, MSR and SWAPGS policy is tested.
4. The task model supplies PID, address space, handle table and capability grants from kernel-owned state.
5. The dispatcher validates production System operation IDs, operation-specific payloads, quotas, cancellation and status mapping.
6. QEMU tests enter ring 3, exercise valid calls, reject malformed state and prove that kernel addresses and ungranted operations are inaccessible.

The current bootstrap's local console.write/process.exit IDs are not aliases for Reaper System operation IDs. The first-process smoke path does not yet prove that the production Reaper System catalogue is dispatched by the kernel.
