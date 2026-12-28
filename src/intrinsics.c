#include "reaper/intrinsics.h"

#include <stdio.h>
#include <string.h>

#define TARGETS_ALL REAPER_INTRINSIC_TARGET_ALL
#define TARGETS_NATIVE (REAPER_INTRINSIC_TARGET_HOSTED | \
                        REAPER_INTRINSIC_TARGET_FREESTANDING | \
                        REAPER_INTRINSIC_TARGET_KERNEL)
#define TARGETS_HOST REAPER_INTRINSIC_TARGET_HOSTED
#define TARGETS_KERNEL (REAPER_INTRINSIC_TARGET_HOSTED | REAPER_INTRINSIC_TARGET_KERNEL)

#define INTR(id_value, label, signature_text, domain_value, min_value, max_value, \
             min_type, max_type, targets, effects, capabilities, backend_value, \
             status_value, host_op, lowering_name, flag_bits) \
    { id_value, label, signature_text, domain_value, min_value, max_value, \
      min_type, max_type, targets, effects, capabilities, backend_value, \
      status_value, host_op, lowering_name, flag_bits }

static const ReaperIntrinsicInfo INTRINSICS[] = {
    INTR(REAPER_INTRINSIC_MEM_ALLOC, "mem.alloc", "alloc(size: usize) -> Result<OwnedPtr, AllocError>",
         REAPER_INTRINSIC_DOMAIN_MEMORY, 1, 1, 0, 0, TARGETS_NATIVE,
         REAPER_INTRINSIC_EFFECT_ALLOCATE | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
         REAPER_INTRINSIC_CAP_MEMORY_ALLOC, REAPER_INTRINSIC_BACKEND_PYTYLIKI,
         REAPER_INTRINSIC_STATUS_ADAPTER_REQUIRED, REAPER_SYSTEM_OP_INVALID,
         "pytyliki.memory.allocate", REAPER_INTRINSIC_FLAG_ALLOCATES | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_MEM_FREE, "mem.free", "free(allocation: OwnedPtr) -> Result<(), MemoryError>",
         REAPER_INTRINSIC_DOMAIN_MEMORY, 1, 1, 0, 0, TARGETS_NATIVE,
         REAPER_INTRINSIC_EFFECT_MEMORY_WRITE, REAPER_INTRINSIC_CAP_MEMORY_ALLOC,
         REAPER_INTRINSIC_BACKEND_PYTYLIKI, REAPER_INTRINSIC_STATUS_ADAPTER_REQUIRED,
         REAPER_SYSTEM_OP_INVALID, "pytyliki.memory.release", REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_MEM_COPY, "mem.copy", "copy(src: &[u8], dst: &mut [u8], len: usize)",
         REAPER_INTRINSIC_DOMAIN_MEMORY, 3, 3, 0, 0, TARGETS_NATIVE,
         REAPER_INTRINSIC_EFFECT_MEMORY_READ | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
         REAPER_INTRINSIC_CAP_MEMORY_ACCESS, REAPER_INTRINSIC_BACKEND_PYTYLIKI,
         REAPER_INTRINSIC_STATUS_ADAPTER_REQUIRED, REAPER_SYSTEM_OP_INVALID,
         "pytyliki.memory.copy_nonoverlap", REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_MEM_MOVE, "mem.move", "move(src: OwnedPtr, dst: &mut EmptySlot)",
         REAPER_INTRINSIC_DOMAIN_MEMORY, 2, 2, 0, 0, TARGETS_NATIVE,
         REAPER_INTRINSIC_EFFECT_MEMORY_WRITE, REAPER_INTRINSIC_CAP_MEMORY_ALLOC,
         REAPER_INTRINSIC_BACKEND_PYTYLIKI, REAPER_INTRINSIC_STATUS_ADAPTER_REQUIRED,
         REAPER_SYSTEM_OP_INVALID, "pytyliki.ownership.transfer", REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_MEM_ZERO, "mem.zero", "zero(dst: &mut [u8], len: usize)",
         REAPER_INTRINSIC_DOMAIN_MEMORY, 2, 2, 0, 0, TARGETS_NATIVE,
         REAPER_INTRINSIC_EFFECT_MEMORY_WRITE, REAPER_INTRINSIC_CAP_MEMORY_ACCESS,
         REAPER_INTRINSIC_BACKEND_PYTYLIKI, REAPER_INTRINSIC_STATUS_ADAPTER_REQUIRED,
         REAPER_SYSTEM_OP_INVALID, "pytyliki.memory.fill_zero", REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_MEM_ALIGN, "mem.align", "align(ptr: *mut u8, boundary: usize) -> *mut u8",
         REAPER_INTRINSIC_DOMAIN_MEMORY, 2, 2, 0, 0, TARGETS_NATIVE,
         REAPER_INTRINSIC_EFFECT_UNSAFE, REAPER_INTRINSIC_CAP_MEMORY_UNSAFE,
         REAPER_INTRINSIC_BACKEND_PYTYLIKI, REAPER_INTRINSIC_STATUS_ADAPTER_REQUIRED,
         REAPER_SYSTEM_OP_INVALID, "pytyliki.memory.align_checked",
         REAPER_INTRINSIC_FLAG_UNSAFE | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_TYPE_SIZEOF, "type.sizeof", "sizeof<T>() -> usize",
         REAPER_INTRINSIC_DOMAIN_MEMORY, 0, 0, 1, 1, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_COMPILER, REAPER_INTRINSIC_STATUS_COMPTIME_CONTRACT,
         REAPER_SYSTEM_OP_INVALID, "type.layout.sizeof", REAPER_INTRINSIC_FLAG_COMPTIME | REAPER_INTRINSIC_FLAG_REQUIRES_LAYOUT),
    INTR(REAPER_INTRINSIC_TYPE_OFFSETOF, "type.offsetof", "offsetof<T>(field: FieldName) -> usize",
         REAPER_INTRINSIC_DOMAIN_MEMORY, 1, 1, 1, 1, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_COMPILER, REAPER_INTRINSIC_STATUS_COMPTIME_CONTRACT,
         REAPER_SYSTEM_OP_INVALID, "type.layout.field_offset", REAPER_INTRINSIC_FLAG_COMPTIME | REAPER_INTRINSIC_FLAG_REQUIRES_LAYOUT),
    INTR(REAPER_INTRINSIC_UNSAFE_CAST, "unsafe.cast", "cast<T>(value: Source) -> T",
         REAPER_INTRINSIC_DOMAIN_MEMORY, 1, 1, 1, 1, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_UNSAFE, REAPER_INTRINSIC_CAP_MEMORY_UNSAFE,
         REAPER_INTRINSIC_BACKEND_COMPILER, REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED,
         REAPER_SYSTEM_OP_INVALID, "ir.cast.explicit", REAPER_INTRINSIC_FLAG_UNSAFE),
    INTR(REAPER_INTRINSIC_VALUE_INIT, "value.init", "init<T>(slot: &mut T, value: T)",
         REAPER_INTRINSIC_DOMAIN_MEMORY, 2, 2, 1, 1, TARGETS_NATIVE,
         REAPER_INTRINSIC_EFFECT_MEMORY_WRITE, REAPER_INTRINSIC_CAP_MEMORY_ACCESS,
         REAPER_INTRINSIC_BACKEND_PYTYLIKI, REAPER_INTRINSIC_STATUS_ADAPTER_REQUIRED,
         REAPER_SYSTEM_OP_INVALID, "pytyliki.memory.initialize", REAPER_INTRINSIC_FLAG_SIDE_EFFECT),

    INTR(REAPER_INTRINSIC_FLOW_BRANCH, "flow.branch", "branch(condition: bool, yes: Block, no: Block)",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 3, 3, 0, 0, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_CANONICAL_IR, REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED,
         REAPER_SYSTEM_OP_INVALID, "ir.branch", 0),
    INTR(REAPER_INTRINSIC_FLOW_LOOP, "flow.loop", "loop(start: Int, end: Int, step: Int)",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 3, 3, 0, 0, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_CANONICAL_IR, REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED,
         REAPER_SYSTEM_OP_INVALID, "ir.loop.control_flow_graph", 0),
    INTR(REAPER_INTRINSIC_FLOW_JUMP, "flow.jump", "jump(target: Label)",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 1, 1, 0, 0, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_CANONICAL_IR, REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED,
         REAPER_SYSTEM_OP_INVALID, "ir.jump", 0),
    INTR(REAPER_INTRINSIC_FLOW_CALL, "flow.call", "call(function: Function, arguments: Pack)",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 2, 2, 0, 0, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_CANONICAL_IR, REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED,
         REAPER_SYSTEM_OP_INVALID, "ir.call", 0),
    INTR(REAPER_INTRINSIC_FLOW_RETURN, "flow.return", "return(value?: T)",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 0, 1, 0, 0, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_CANONICAL_IR, REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED,
         REAPER_SYSTEM_OP_INVALID, "ir.return", 0),
    INTR(REAPER_INTRINSIC_FLOW_MATCH, "flow.match", "match(value: T, arms: MatchArms)",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 2, 2, 0, 0, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_CANONICAL_IR, REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED,
         REAPER_SYSTEM_OP_INVALID, "ir.match.decision_tree", 0),
    INTR(REAPER_INTRINSIC_FLOW_SWITCH, "flow.switch", "switch(value: Discrete, cases: CaseTable)",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 2, 2, 0, 0, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_CANONICAL_IR, REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED,
         REAPER_SYSTEM_OP_INVALID, "ir.switch.jump_table_or_tree", 0),
    INTR(REAPER_INTRINSIC_FLOW_AWAIT, "flow.await", "await(future: Future<T>) -> T",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 1, 1, 0, 0,
         REAPER_INTRINSIC_TARGET_HOSTED | REAPER_INTRINSIC_TARGET_WASM32,
         REAPER_INTRINSIC_EFFECT_SUSPEND | REAPER_INTRINSIC_EFFECT_THREAD,
         REAPER_INTRINSIC_CAP_THREAD_CONTROL, REAPER_INTRINSIC_BACKEND_CONCURRENCY_RUNTIME,
         REAPER_INTRINSIC_STATUS_NOT_IMPLEMENTED, REAPER_SYSTEM_OP_INVALID,
         "runtime.coroutine.await", REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_FLOW_YIELD, "flow.yield", "yield(value?: T)",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 0, 1, 0, 0, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_SUSPEND, 0, REAPER_INTRINSIC_BACKEND_CANONICAL_IR,
         REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED, REAPER_SYSTEM_OP_INVALID,
         "ir.yield", 0),
    INTR(REAPER_INTRINSIC_FLOW_PANIC, "flow.panic", "panic(message: String) -> Never",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 1, 1, 0, 0, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_PANIC, 0, REAPER_INTRINSIC_BACKEND_RUNTIME,
         REAPER_INTRINSIC_STATUS_NOT_IMPLEMENTED, REAPER_SYSTEM_OP_INVALID,
         "runtime.panic", REAPER_INTRINSIC_FLAG_SIDE_EFFECT),

    INTR(REAPER_INTRINSIC_IO_OPEN, "io.open", "open(path: Path, flags: OpenFlags) -> Result<Handle, IoError>",
         REAPER_INTRINSIC_DOMAIN_IO, 2, 2, 0, 0, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_IO, REAPER_INTRINSIC_CAP_FS_HANDLE,
         REAPER_INTRINSIC_BACKEND_SYSTEM_HOST, REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE,
         REAPER_SYSTEM_FS_OPEN, "system.host.fs_open", REAPER_INTRINSIC_FLAG_HOST_BOUNDARY | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_IO_READ, "io.read", "read(handle: Handle, dst: &mut [u8], len: usize)",
         REAPER_INTRINSIC_DOMAIN_IO, 3, 3, 0, 0, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_IO | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
         REAPER_INTRINSIC_CAP_FS_READ | REAPER_INTRINSIC_CAP_MEMORY_ACCESS,
         REAPER_INTRINSIC_BACKEND_SYSTEM_HOST, REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE,
         REAPER_SYSTEM_FS_READ, "system.host.fs_read", REAPER_INTRINSIC_FLAG_HOST_BOUNDARY | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_IO_WRITE, "io.write", "write(handle: Handle, src: &[u8], len: usize)",
         REAPER_INTRINSIC_DOMAIN_IO, 3, 3, 0, 0, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_IO | REAPER_INTRINSIC_EFFECT_MEMORY_READ,
         REAPER_INTRINSIC_CAP_FS_WRITE | REAPER_INTRINSIC_CAP_MEMORY_ACCESS,
         REAPER_INTRINSIC_BACKEND_SYSTEM_HOST, REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE,
         REAPER_SYSTEM_FS_WRITE, "system.host.fs_write", REAPER_INTRINSIC_FLAG_HOST_BOUNDARY | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_IO_CLOSE, "io.close", "close(handle: OwnedHandle) -> Result<(), IoError>",
         REAPER_INTRINSIC_DOMAIN_IO, 1, 1, 0, 0, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_IO, REAPER_INTRINSIC_CAP_FS_HANDLE,
         REAPER_INTRINSIC_BACKEND_SYSTEM_HOST, REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE,
         REAPER_SYSTEM_FS_CLOSE, "system.host.fs_close", REAPER_INTRINSIC_FLAG_HOST_BOUNDARY | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_MEM_MMAP, "mem.mmap", "mmap(region: Region, len: usize, protection: Protection)",
         REAPER_INTRINSIC_DOMAIN_MEMORY, 3, 3, 0, 0, TARGETS_NATIVE,
         REAPER_INTRINSIC_EFFECT_IO | REAPER_INTRINSIC_EFFECT_ALLOCATE | REAPER_INTRINSIC_EFFECT_UNSAFE,
         REAPER_INTRINSIC_CAP_MMAP | REAPER_INTRINSIC_CAP_MEMORY_UNSAFE,
         REAPER_INTRINSIC_BACKEND_PLATFORM_ADAPTER, REAPER_INTRINSIC_STATUS_ADAPTER_REQUIRED,
         REAPER_SYSTEM_OP_INVALID, "platform.memory.map_authorized", REAPER_INTRINSIC_FLAG_UNSAFE | REAPER_INTRINSIC_FLAG_SIDE_EFFECT | REAPER_INTRINSIC_FLAG_ALLOCATES),
    INTR(REAPER_INTRINSIC_DEVICE_IOCTL, "device.ioctl", "ioctl(handle: DeviceHandle, command: Command, payload: Payload)",
         REAPER_INTRINSIC_DOMAIN_IO, 3, 3, 0, 0, TARGETS_KERNEL,
         REAPER_INTRINSIC_EFFECT_IO | REAPER_INTRINSIC_EFFECT_UNSAFE,
         REAPER_INTRINSIC_CAP_DEVICE_CONTROL, REAPER_INTRINSIC_BACKEND_PLATFORM_ADAPTER,
         REAPER_INTRINSIC_STATUS_ADAPTER_REQUIRED, REAPER_SYSTEM_OP_INVALID,
         "platform.device.control_authorized", REAPER_INTRINSIC_FLAG_UNSAFE | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_PROCESS_SPAWN, "process.spawn", "spawn(program: Path, arguments: ArgList) -> Result<Process, ProcessError>",
         REAPER_INTRINSIC_DOMAIN_IO, 2, 2, 0, 0, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_PROCESS | REAPER_INTRINSIC_EFFECT_IO,
         REAPER_INTRINSIC_CAP_PROCESS_CONTROL, REAPER_INTRINSIC_BACKEND_SYSTEM_HOST,
         REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE, REAPER_SYSTEM_PROCESS_SPAWN,
         "system.host.process_spawn_structured", REAPER_INTRINSIC_FLAG_HOST_BOUNDARY | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_PROCESS_WAIT, "process.wait", "wait(process: Process) -> ExitStatus",
         REAPER_INTRINSIC_DOMAIN_IO, 1, 1, 0, 0, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_PROCESS | REAPER_INTRINSIC_EFFECT_THREAD,
         REAPER_INTRINSIC_CAP_PROCESS_INSPECT, REAPER_INTRINSIC_BACKEND_SYSTEM_HOST,
         REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE, REAPER_SYSTEM_PROCESS_WAIT,
         "system.host.process_wait", REAPER_INTRINSIC_FLAG_HOST_BOUNDARY | REAPER_INTRINSIC_FLAG_MAY_BLOCK | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_PROCESS_SIGNAL, "process.signal", "signal(process: Process, signal: Signal)",
         REAPER_INTRINSIC_DOMAIN_IO, 2, 2, 0, 0, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_PROCESS, REAPER_INTRINSIC_CAP_PROCESS_CONTROL,
         REAPER_INTRINSIC_BACKEND_SYSTEM_HOST, REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE,
         REAPER_SYSTEM_PROCESS_SIGNAL, "system.host.process_signal", REAPER_INTRINSIC_FLAG_HOST_BOUNDARY | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_CLOCK_NOW, "clock.now", "clock_now() -> MonotonicTime",
         REAPER_INTRINSIC_DOMAIN_IO, 0, 0, 0, 0, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_CLOCK, REAPER_INTRINSIC_CAP_CLOCK,
         REAPER_INTRINSIC_BACKEND_SYSTEM_HOST, REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE,
         REAPER_SYSTEM_CLOCK_MONOTONIC_NS, "system.host.clock_monotonic_ns", REAPER_INTRINSIC_FLAG_HOST_BOUNDARY),

    INTR(REAPER_INTRINSIC_THREAD_CREATE, "thread.create", "thread_create(function: Function, argument: Value) -> Thread",
         REAPER_INTRINSIC_DOMAIN_CONCURRENCY, 2, 2, 0, 0, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_THREAD, REAPER_INTRINSIC_CAP_THREAD_CONTROL,
         REAPER_INTRINSIC_BACKEND_SYSTEM_HOST, REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE,
         REAPER_SYSTEM_THREAD_SPAWN, "system.host.thread_spawn", REAPER_INTRINSIC_FLAG_HOST_BOUNDARY | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_MUTEX_LOCK, "sync.mutex_lock", "mutex_lock(mutex: &Mutex)",
         REAPER_INTRINSIC_DOMAIN_CONCURRENCY, 1, 1, 0, 0, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_SYNC | REAPER_INTRINSIC_EFFECT_THREAD,
         REAPER_INTRINSIC_CAP_SYNC, REAPER_INTRINSIC_BACKEND_SYSTEM_HOST,
         REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE, REAPER_SYSTEM_SYNC_MUTEX_LOCK,
         "system.host.mutex_lock", REAPER_INTRINSIC_FLAG_HOST_BOUNDARY | REAPER_INTRINSIC_FLAG_MAY_BLOCK | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_MUTEX_UNLOCK, "sync.mutex_unlock", "mutex_unlock(mutex: &Mutex)",
         REAPER_INTRINSIC_DOMAIN_CONCURRENCY, 1, 1, 0, 0, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_SYNC, REAPER_INTRINSIC_CAP_SYNC,
         REAPER_INTRINSIC_BACKEND_SYSTEM_HOST, REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE,
         REAPER_SYSTEM_SYNC_MUTEX_UNLOCK, "system.host.mutex_unlock", REAPER_INTRINSIC_FLAG_HOST_BOUNDARY | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_ATOMIC_LOAD, "atomic.load", "atomic_load<T>(value: &Atomic<T>, order: MemoryOrder)",
         REAPER_INTRINSIC_DOMAIN_CONCURRENCY, 2, 2, 1, 1, TARGETS_NATIVE,
         REAPER_INTRINSIC_EFFECT_ATOMIC, REAPER_INTRINSIC_CAP_ATOMIC,
         REAPER_INTRINSIC_BACKEND_CANONICAL_IR, REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED,
         REAPER_SYSTEM_OP_INVALID, "target.atomic.load", 0),
    INTR(REAPER_INTRINSIC_ATOMIC_STORE, "atomic.store", "atomic_store<T>(value: &Atomic<T>, next: T, order: MemoryOrder)",
         REAPER_INTRINSIC_DOMAIN_CONCURRENCY, 3, 3, 1, 1, TARGETS_NATIVE,
         REAPER_INTRINSIC_EFFECT_ATOMIC, REAPER_INTRINSIC_CAP_ATOMIC,
         REAPER_INTRINSIC_BACKEND_CANONICAL_IR, REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED,
         REAPER_SYSTEM_OP_INVALID, "target.atomic.store", 0),
    INTR(REAPER_INTRINSIC_ATOMIC_COMPARE_SWAP, "atomic.compare_swap", "atomic_cmp_swap<T>(value: &Atomic<T>, expected: T, desired: T)",
         REAPER_INTRINSIC_DOMAIN_CONCURRENCY, 3, 3, 1, 1, TARGETS_NATIVE,
         REAPER_INTRINSIC_EFFECT_ATOMIC, REAPER_INTRINSIC_CAP_ATOMIC,
         REAPER_INTRINSIC_BACKEND_CANONICAL_IR, REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED,
         REAPER_SYSTEM_OP_INVALID, "target.atomic.compare_exchange", 0),
    INTR(REAPER_INTRINSIC_CHANNEL_SEND, "channel.send", "channel_send<T>(channel: &Sender<T>, value: T)",
         REAPER_INTRINSIC_DOMAIN_CONCURRENCY, 2, 2, 1, 1, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_CHANNEL | REAPER_INTRINSIC_EFFECT_THREAD,
         REAPER_INTRINSIC_CAP_CHANNEL, REAPER_INTRINSIC_BACKEND_CONCURRENCY_RUNTIME,
         REAPER_INTRINSIC_STATUS_NOT_IMPLEMENTED, REAPER_SYSTEM_OP_INVALID,
         "runtime.channel.send", REAPER_INTRINSIC_FLAG_MAY_BLOCK | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_CHANNEL_RECEIVE, "channel.receive", "channel_recv<T>(channel: &Receiver<T>) -> T",
         REAPER_INTRINSIC_DOMAIN_CONCURRENCY, 1, 1, 1, 1, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_CHANNEL | REAPER_INTRINSIC_EFFECT_THREAD,
         REAPER_INTRINSIC_CAP_CHANNEL, REAPER_INTRINSIC_BACKEND_CONCURRENCY_RUNTIME,
         REAPER_INTRINSIC_STATUS_NOT_IMPLEMENTED, REAPER_SYSTEM_OP_INVALID,
         "runtime.channel.receive", REAPER_INTRINSIC_FLAG_MAY_BLOCK | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_BARRIER_WAIT, "sync.barrier_wait", "barrier_wait(barrier: &Barrier)",
         REAPER_INTRINSIC_DOMAIN_CONCURRENCY, 1, 1, 0, 0, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_SYNC | REAPER_INTRINSIC_EFFECT_THREAD,
         REAPER_INTRINSIC_CAP_SYNC, REAPER_INTRINSIC_BACKEND_CONCURRENCY_RUNTIME,
         REAPER_INTRINSIC_STATUS_NOT_IMPLEMENTED, REAPER_SYSTEM_OP_INVALID,
         "runtime.barrier.wait", REAPER_INTRINSIC_FLAG_MAY_BLOCK | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_THREAD_SLEEP, "thread.sleep", "sleep(duration: Duration)",
         REAPER_INTRINSIC_DOMAIN_CONCURRENCY, 1, 1, 0, 0, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_THREAD | REAPER_INTRINSIC_EFFECT_CLOCK,
         REAPER_INTRINSIC_CAP_THREAD_CONTROL | REAPER_INTRINSIC_CAP_CLOCK,
         REAPER_INTRINSIC_BACKEND_SYSTEM_HOST, REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE,
         REAPER_SYSTEM_THREAD_SLEEP, "system.host.thread_sleep", REAPER_INTRINSIC_FLAG_HOST_BOUNDARY | REAPER_INTRINSIC_FLAG_MAY_BLOCK | REAPER_INTRINSIC_FLAG_SIDE_EFFECT),

    INTR(REAPER_INTRINSIC_META_TYPE_NAME, "meta.type_name", "type_name<T>() -> &'static str",
         REAPER_INTRINSIC_DOMAIN_META, 0, 0, 1, 1, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_COMPILER, REAPER_INTRINSIC_STATUS_COMPTIME_CONTRACT,
         REAPER_SYSTEM_OP_INVALID, "type.metadata.name", REAPER_INTRINSIC_FLAG_COMPTIME),
    INTR(REAPER_INTRINSIC_META_HAS_FIELD, "meta.has_field", "has_field<T>(field: FieldName) -> bool",
         REAPER_INTRINSIC_DOMAIN_META, 1, 1, 1, 1, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_COMPILER, REAPER_INTRINSIC_STATUS_COMPTIME_CONTRACT,
         REAPER_SYSTEM_OP_INVALID, "type.metadata.has_field", REAPER_INTRINSIC_FLAG_COMPTIME | REAPER_INTRINSIC_FLAG_REQUIRES_LAYOUT),
    INTR(REAPER_INTRINSIC_META_COMPILE_TIME_ASSERT, "meta.compile_time_assert", "compile_time_assert(condition: ConstBool)",
         REAPER_INTRINSIC_DOMAIN_META, 1, 1, 0, 0, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_META, 0, REAPER_INTRINSIC_BACKEND_COMPILER,
         REAPER_INTRINSIC_STATUS_COMPTIME_CONTRACT, REAPER_SYSTEM_OP_INVALID,
         "compiler.static_assert", REAPER_INTRINSIC_FLAG_COMPTIME),
    INTR(REAPER_INTRINSIC_META_MACRO_EXPAND, "meta.macro_expand", "macro_expand(tree: SyntaxTree) -> SyntaxTree",
         REAPER_INTRINSIC_DOMAIN_META, 1, 1, 0, 0, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_META, 0, REAPER_INTRINSIC_BACKEND_COMPILER,
         REAPER_INTRINSIC_STATUS_NOT_IMPLEMENTED, REAPER_SYSTEM_OP_INVALID,
         "compiler.macro.expand_ast", REAPER_INTRINSIC_FLAG_COMPTIME),
    INTR(REAPER_INTRINSIC_META_REFLECT, "meta.reflect", "reflect<T>(value: &T) -> TypeMetadata",
         REAPER_INTRINSIC_DOMAIN_META, 1, 1, 1, 1, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_REFLECT, REAPER_INTRINSIC_CAP_REFLECT,
         REAPER_INTRINSIC_BACKEND_COMPILER, REAPER_INTRINSIC_STATUS_NOT_IMPLEMENTED,
         REAPER_SYSTEM_OP_INVALID, "type.metadata.reflect", 0),
    INTR(REAPER_INTRINSIC_META_SERIALIZE, "meta.serialize", "serialize<T>(value: &T, format: Format) -> Bytes",
         REAPER_INTRINSIC_DOMAIN_META, 2, 2, 1, 1, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_SERIALIZE, REAPER_INTRINSIC_CAP_SERIALIZE,
         REAPER_INTRINSIC_BACKEND_SERIALIZER, REAPER_INTRINSIC_STATUS_NOT_IMPLEMENTED,
         REAPER_SYSTEM_OP_INVALID, "serializer.encode.versioned", 0),
    INTR(REAPER_INTRINSIC_META_DESERIALIZE, "meta.deserialize", "deserialize<T>(bytes: &[u8]) -> Result<T, DecodeError>",
         REAPER_INTRINSIC_DOMAIN_META, 1, 1, 1, 1, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_SERIALIZE, REAPER_INTRINSIC_CAP_SERIALIZE,
         REAPER_INTRINSIC_BACKEND_SERIALIZER, REAPER_INTRINSIC_STATUS_NOT_IMPLEMENTED,
         REAPER_SYSTEM_OP_INVALID, "serializer.decode.checked", 0),
    INTR(REAPER_INTRINSIC_META_HASH, "meta.hash", "hash<T>(value: &T) -> Hash",
         REAPER_INTRINSIC_DOMAIN_META, 1, 1, 1, 1, TARGETS_ALL,
         0, 0, REAPER_INTRINSIC_BACKEND_COMPILER,
         REAPER_INTRINSIC_STATUS_NOT_IMPLEMENTED, REAPER_SYSTEM_OP_INVALID,
         "hash.stable.canonical", 0),
    INTR(REAPER_INTRINSIC_DEBUG_TRACE, "debug.trace", "trace(point: TracePoint)",
         REAPER_INTRINSIC_DOMAIN_META, 1, 1, 0, 0, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_DEBUG, REAPER_INTRINSIC_CAP_DEBUG,
         REAPER_INTRINSIC_BACKEND_CANONICAL_IR, REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED,
         REAPER_SYSTEM_OP_INVALID, "ir.debug.tracepoint", REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_OPT_INLINE_HINT, "opt.inline_hint", "inline_hint(function: Function)",
         REAPER_INTRINSIC_DOMAIN_META, 1, 1, 0, 0, TARGETS_ALL,
         0, 0, REAPER_INTRINSIC_BACKEND_OPTIMIZER,
         REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED, REAPER_SYSTEM_OP_INVALID,
         "optimizer.inline.hint", 0),
    INTR(REAPER_INTRINSIC_VOLT15_EXECUTE, "volt15.execute",
         "execute(module_id: U32, context: &Volt15Context, output: &mut Volt15Result) -> Volt15Status",
         REAPER_INTRINSIC_DOMAIN_PRESENTATION, 3, 3, 0, 0, TARGETS_HOST,
         REAPER_INTRINSIC_EFFECT_MEMORY_READ | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
         REAPER_INTRINSIC_CAP_MEMORY_ACCESS, REAPER_INTRINSIC_BACKEND_RUNTIME,
         REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME, REAPER_SYSTEM_OP_INVALID,
         "runtime.reaper_volt15.execute.v1", REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
/* The v1 construct family is implemented by reaper_constructs_runtime. */
    INTR(REAPER_INTRINSIC_CONSTRUCT_LATCH_GATE, "construct.latch_gate",
         "latch_gate.step(gate: &mut LatchGate, value: U64, tick: U64) -> Bool",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 3, 3, 0, 0, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_MEMORY_READ | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
         REAPER_INTRINSIC_CAP_MEMORY_ACCESS, REAPER_INTRINSIC_BACKEND_RUNTIME,
         REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME, REAPER_SYSTEM_OP_INVALID,
         "runtime.reaper_latch_gate_step.v1", REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_CONSTRUCT_WEAVE_BUS, "construct.weave_bus",
         "weave_bus.try_send(bus: &mut WeaveBus, event: WeaveEvent) -> Result<(), Full>",
         REAPER_INTRINSIC_DOMAIN_CONCURRENCY, 2, 2, 0, 0, TARGETS_NATIVE,
         REAPER_INTRINSIC_EFFECT_CHANNEL | REAPER_INTRINSIC_EFFECT_THREAD | REAPER_INTRINSIC_EFFECT_ATOMIC,
         REAPER_INTRINSIC_CAP_CHANNEL | REAPER_INTRINSIC_CAP_ATOMIC,
         REAPER_INTRINSIC_BACKEND_RUNTIME, REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME,
         REAPER_SYSTEM_OP_INVALID, "runtime.reaper_weave_bus_try_send.v1",
         REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_CONSTRUCT_SHARD_RING, "construct.shard_ring",
         "shard_ring.select(shards: U32, key: U64) -> U32",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 2, 2, 0, 0, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_RUNTIME, REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME,
         REAPER_SYSTEM_OP_INVALID, "runtime.reaper_shard_ring_select.v1", 0),
    INTR(REAPER_INTRINSIC_CONSTRUCT_PULSE_CLOCK, "construct.pulse_clock",
         "pulse_clock.advance(clock: &mut PulseClock, elapsed_ns: U64) -> PulseBatch",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 2, 2, 0, 0, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_MEMORY_READ | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
         REAPER_INTRINSIC_CAP_MEMORY_ACCESS, REAPER_INTRINSIC_BACKEND_RUNTIME,
         REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME, REAPER_SYSTEM_OP_INVALID,
         "runtime.reaper_pulse_clock_advance.v1", REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_CONSTRUCT_LENS_MASK, "construct.lens_mask",
         "lens_mask.intersect(source: Rect, clip: Rect) -> Rect",
         REAPER_INTRINSIC_DOMAIN_PRESENTATION, 2, 2, 0, 0, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_RUNTIME, REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME,
         REAPER_SYSTEM_OP_INVALID, "runtime.reaper_lens_mask_intersect.v1", 0),
    INTR(REAPER_INTRINSIC_CONSTRUCT_VAULT_SLOT, "construct.vault_slot",
         "vault_slot.save(slot: &mut VaultSlot, bytes: &[U8]) -> SnapshotId",
         REAPER_INTRINSIC_DOMAIN_MEMORY, 2, 2, 0, 0, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_MEMORY_READ | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE |
             REAPER_INTRINSIC_EFFECT_SERIALIZE,
         REAPER_INTRINSIC_CAP_MEMORY_ACCESS | REAPER_INTRINSIC_CAP_SERIALIZE,
         REAPER_INTRINSIC_BACKEND_RUNTIME, REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME,
         REAPER_SYSTEM_OP_INVALID, "runtime.reaper_vault_slot_save.v1",
         REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_CONSTRUCT_MESH_GRID, "construct.mesh_grid",
         "mesh_grid.snap(point: PointI32, origin: PointI32, step: U32) -> PointI32",
         REAPER_INTRINSIC_DOMAIN_PRESENTATION, 3, 3, 0, 0, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_RUNTIME, REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME,
         REAPER_SYSTEM_OP_INVALID, "runtime.reaper_mesh_grid_snap.v1", 0),
    INTR(REAPER_INTRINSIC_CONSTRUCT_COIL_QUEUE, "construct.coil_queue",
         "coil_queue.push(queue: &mut CoilQueue, item: CoilItem) -> Result<(), Full>",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 2, 2, 0, 0, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_MEMORY_READ | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
         REAPER_INTRINSIC_CAP_MEMORY_ACCESS, REAPER_INTRINSIC_BACKEND_RUNTIME,
         REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME, REAPER_SYSTEM_OP_INVALID,
         "runtime.reaper_coil_queue_push.v1", REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_CONSTRUCT_PRISM_TOKEN, "construct.prism_token",
         "prism_token.make(kind: TokenKind, value: U32) -> ThemeToken",
         REAPER_INTRINSIC_DOMAIN_PRESENTATION, 2, 2, 0, 0, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_RUNTIME, REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME,
         REAPER_SYSTEM_OP_INVALID, "runtime.reaper_prism_token_make.v1", 0),
    INTR(REAPER_INTRINSIC_CONSTRUCT_FORK_GUARD, "construct.fork_guard",
         "fork_guard.arrive(guard: &mut ForkGuard, generation: U64) -> Arrival",
         REAPER_INTRINSIC_DOMAIN_CONCURRENCY, 2, 2, 0, 0, TARGETS_NATIVE,
         REAPER_INTRINSIC_EFFECT_SYNC | REAPER_INTRINSIC_EFFECT_THREAD |
             REAPER_INTRINSIC_EFFECT_ATOMIC,
         REAPER_INTRINSIC_CAP_SYNC | REAPER_INTRINSIC_CAP_ATOMIC,
         REAPER_INTRINSIC_BACKEND_RUNTIME, REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME,
         REAPER_SYSTEM_OP_INVALID, "runtime.reaper_fork_guard_arrive.v1",
         REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_CONSTRUCT_DRIFT_CLAMP, "construct.drift_clamp",
         "drift_clamp(value: I64, minimum: I64, maximum: I64) -> I64",
         REAPER_INTRINSIC_DOMAIN_PRESENTATION, 3, 3, 0, 0, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_RUNTIME, REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME,
         REAPER_SYSTEM_OP_INVALID, "runtime.reaper_drift_clamp_i64.v1", 0),
    INTR(REAPER_INTRINSIC_CONSTRUCT_TAPE_FRAME, "construct.tape_frame",
         "tape_frame.record(tape: &mut TapeFrame, frame: &[U8]) -> Sequence",
         REAPER_INTRINSIC_DOMAIN_MEMORY, 2, 2, 0, 0, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_MEMORY_READ | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
         REAPER_INTRINSIC_CAP_MEMORY_ACCESS, REAPER_INTRINSIC_BACKEND_RUNTIME,
         REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME, REAPER_SYSTEM_OP_INVALID,
         "runtime.reaper_tape_frame_record.v1", REAPER_INTRINSIC_FLAG_SIDE_EFFECT),
    INTR(REAPER_INTRINSIC_CONSTRUCT_FLUX_BRIDGE, "construct.flux_bridge",
         "flux_bridge.lower(instruction: FlowInstruction) -> C17Operation",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 1, 1, 0, 0, TARGETS_NATIVE, 0, 0,
         REAPER_INTRINSIC_BACKEND_RUNTIME, REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME,
         REAPER_SYSTEM_OP_INVALID, "runtime.reaper_flux_bridge_lower.v1", 0),
    INTR(REAPER_INTRINSIC_CONSTRUCT_SNAP_RULER, "construct.snap_ruler",
         "snap_ruler.snap(value: I64, origin: I64, step: U32) -> I64",
         REAPER_INTRINSIC_DOMAIN_PRESENTATION, 3, 3, 0, 0, TARGETS_ALL, 0, 0,
         REAPER_INTRINSIC_BACKEND_RUNTIME, REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME,
         REAPER_SYSTEM_OP_INVALID, "runtime.reaper_snap_ruler_snap.v1", 0),
    INTR(REAPER_INTRINSIC_CONSTRUCT_VOID_SINK, "construct.void_sink",
         "void_sink.accept(sink: &mut VoidSink, level: U8) -> Bool",
         REAPER_INTRINSIC_DOMAIN_CONTROL, 2, 2, 0, 0, TARGETS_ALL,
         REAPER_INTRINSIC_EFFECT_MEMORY_READ | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
         REAPER_INTRINSIC_CAP_MEMORY_ACCESS, REAPER_INTRINSIC_BACKEND_RUNTIME,
         REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME, REAPER_SYSTEM_OP_INVALID,
         "runtime.reaper_void_sink_accept.v1", REAPER_INTRINSIC_FLAG_SIDE_EFFECT)
};

static void clear_error(ReaperIntrinsicError *error) {
    if (error == NULL) return;
    error->code = REAPER_INTRINSIC_OK;
    error->intrinsic[0] = '\0';
    error->message[0] = '\0';
}

static ReaperIntrinsicResult fail(
    ReaperIntrinsicError *error,
    ReaperIntrinsicResult code,
    const char *name,
    const char *message
) {
    if (error != NULL) {
        error->code = code;
        (void)snprintf(error->intrinsic, sizeof error->intrinsic, "%s",
                       name != NULL ? name : "");
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return code;
}

static int is_single_target(uint32_t target) {
    return target != 0U && (target & (target - 1U)) == 0U &&
           (target & REAPER_INTRINSIC_TARGET_ALL) != 0U;
}

size_t reaper_intrinsic_count(void) {
    return sizeof INTRINSICS / sizeof INTRINSICS[0];
}

const ReaperIntrinsicInfo *reaper_intrinsic_at(size_t index) {
    if (index >= reaper_intrinsic_count()) return NULL;
    return &INTRINSICS[index];
}

const ReaperIntrinsicInfo *reaper_intrinsic_find(const char *name) {
    size_t index;
    if (name == NULL || name[0] == '\0') return NULL;
    for (index = 0U; index < reaper_intrinsic_count(); ++index) {
        if (strcmp(INTRINSICS[index].name, name) == 0) return &INTRINSICS[index];
    }
    return NULL;
}

const ReaperIntrinsicInfo *reaper_intrinsic_find_id(ReaperIntrinsicId id) {
    size_t index;
    for (index = 0U; index < reaper_intrinsic_count(); ++index) {
        if (INTRINSICS[index].id == id) return &INTRINSICS[index];
    }
    return NULL;
}

ReaperIntrinsicResult reaper_intrinsic_resolve(
    const ReaperIntrinsicRequest *request,
    ReaperIntrinsicPlan *plan,
    ReaperIntrinsicError *error
) {
    const ReaperIntrinsicInfo *info;
    clear_error(error);
    if (plan != NULL) (void)memset(plan, 0, sizeof *plan);
    if (request == NULL || plan == NULL || request->name == NULL ||
        request->name[0] == '\0' || !is_single_target(request->target)) {
        return fail(error, REAPER_INTRINSIC_INVALID_ARGUMENT,
                    request != NULL ? request->name : NULL,
                    "request, plan, intrinsic name and one valid target are required");
    }

    info = reaper_intrinsic_find(request->name);
    if (info == NULL) {
        return fail(error, REAPER_INTRINSIC_NOT_FOUND, request->name,
                    "intrinsic is not present in the v1 catalogue");
    }
    if (request->value_argument_count < (size_t)info->min_value_arguments ||
        request->value_argument_count > (size_t)info->max_value_arguments) {
        return fail(error, REAPER_INTRINSIC_VALUE_ARITY, info->name,
                    "value argument count does not match the intrinsic signature");
    }
    if (request->type_argument_count < (size_t)info->min_type_arguments ||
        request->type_argument_count > (size_t)info->max_type_arguments) {
        return fail(error, REAPER_INTRINSIC_TYPE_ARITY, info->name,
                    "type argument count does not match the intrinsic signature");
    }
    if ((info->target_mask & request->target) == 0U) {
        return fail(error, REAPER_INTRINSIC_TARGET_DENIED, info->name,
                    "intrinsic is not available for the selected target profile");
    }
    if ((info->required_effects & ~request->available_effects) != 0U) {
        return fail(error, REAPER_INTRINSIC_EFFECT_DENIED, info->name,
                    "the caller effect context does not permit this intrinsic");
    }
    if ((info->required_capabilities & ~request->granted_capabilities) != 0U) {
        return fail(error, REAPER_INTRINSIC_CAPABILITY_DENIED, info->name,
                    "the caller does not hold every required intrinsic capability");
    }

    plan->intrinsic = info;
    plan->target = request->target;
    plan->required_effects = info->required_effects;
    plan->required_capabilities = info->required_capabilities;
    plan->host_operation = info->host_operation;
    plan->backend = info->backend;
    plan->status = info->status;
    plan->lowering = info->lowering;
    return REAPER_INTRINSIC_OK;
}

const char *reaper_intrinsic_domain_name(ReaperIntrinsicDomain domain) {
    switch (domain) {
    case REAPER_INTRINSIC_DOMAIN_MEMORY: return "memory";
    case REAPER_INTRINSIC_DOMAIN_CONTROL: return "control";
    case REAPER_INTRINSIC_DOMAIN_IO: return "io";
    case REAPER_INTRINSIC_DOMAIN_CONCURRENCY: return "concurrency";
    case REAPER_INTRINSIC_DOMAIN_META: return "meta";
    case REAPER_INTRINSIC_DOMAIN_PRESENTATION: return "presentation";
    default: return "invalid";
    }
}

const char *reaper_intrinsic_backend_name(ReaperIntrinsicBackend backend) {
    switch (backend) {
    case REAPER_INTRINSIC_BACKEND_COMPILER: return "compiler";
    case REAPER_INTRINSIC_BACKEND_CANONICAL_IR: return "canonical-ir";
    case REAPER_INTRINSIC_BACKEND_PYTYLIKI: return "pytyliki";
    case REAPER_INTRINSIC_BACKEND_SYSTEM_HOST: return "system-host";
    case REAPER_INTRINSIC_BACKEND_PLATFORM_ADAPTER: return "platform-adapter";
    case REAPER_INTRINSIC_BACKEND_CONCURRENCY_RUNTIME: return "concurrency-runtime";
    case REAPER_INTRINSIC_BACKEND_SERIALIZER: return "serializer";
    case REAPER_INTRINSIC_BACKEND_OPTIMIZER: return "optimizer";
    case REAPER_INTRINSIC_BACKEND_RUNTIME: return "runtime";
    default: return "invalid";
    }
}

const char *reaper_intrinsic_status_name(ReaperIntrinsicStatus status) {
    switch (status) {
    case REAPER_INTRINSIC_STATUS_COMPTIME_CONTRACT: return "comptime-contract";
    case REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED: return "ir-lowering-defined";
    case REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE: return "host-abi-route";
    case REAPER_INTRINSIC_STATUS_ADAPTER_REQUIRED: return "adapter-required";
    case REAPER_INTRINSIC_STATUS_NOT_IMPLEMENTED: return "not-implemented";
    case REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME: return "native-runtime";
    default: return "invalid";
    }
}

const char *reaper_intrinsic_result_name(ReaperIntrinsicResult result) {
    switch (result) {
    case REAPER_INTRINSIC_OK: return "ok";
    case REAPER_INTRINSIC_INVALID_ARGUMENT: return "invalid-argument";
    case REAPER_INTRINSIC_NOT_FOUND: return "not-found";
    case REAPER_INTRINSIC_VALUE_ARITY: return "value-arity";
    case REAPER_INTRINSIC_TYPE_ARITY: return "type-arity";
    case REAPER_INTRINSIC_TARGET_DENIED: return "target-denied";
    case REAPER_INTRINSIC_EFFECT_DENIED: return "effect-denied";
    case REAPER_INTRINSIC_CAPABILITY_DENIED: return "capability-denied";
    default: return "unknown";
    }
}
