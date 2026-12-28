#include "reaper/intrinsics.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static ReaperIntrinsicResult resolve(
    const char *name,
    size_t value_count,
    size_t type_count,
    uint32_t target,
    uint64_t effects,
    uint64_t capabilities,
    ReaperIntrinsicPlan *plan,
    ReaperIntrinsicError *error
) {
    const ReaperIntrinsicRequest request = {
        name, value_count, type_count, target, effects, capabilities
    };
    return reaper_intrinsic_resolve(&request, plan, error);
}

static void catalogue_is_complete_and_stable(void) {
    size_t index;
    assert(reaper_intrinsic_count() == REAPER_INTRINSIC_CATALOG_COUNT);
    assert(REAPER_INTRINSIC_CATALOG_COUNT == 66U);
    for (index = 0U; index < reaper_intrinsic_count(); ++index) {
        const ReaperIntrinsicInfo *info = reaper_intrinsic_at(index);
        assert(info != NULL);
        assert(info->id != 0);
        assert(info->name != NULL && info->name[0] != '\0');
        assert(info->signature != NULL && info->signature[0] != '\0');
        assert(info->lowering != NULL && info->lowering[0] != '\0');
        assert(info->domain != REAPER_INTRINSIC_DOMAIN_INVALID);
        assert(info->backend != REAPER_INTRINSIC_BACKEND_INVALID);
        assert(info->status != REAPER_INTRINSIC_STATUS_INVALID);
        assert(reaper_intrinsic_find(info->name) == info);
        assert(reaper_intrinsic_find_id(info->id) == info);
        assert(reaper_intrinsic_at(index + REAPER_INTRINSIC_CATALOG_COUNT) == NULL);
    }
    assert(reaper_intrinsic_find("MEM.ALLOC") == NULL);
    assert(reaper_intrinsic_find("missing") == NULL);
}

static void memory_intrinsics_require_explicit_authority(void) {
    ReaperIntrinsicPlan plan;
    ReaperIntrinsicError error;
    assert(resolve("mem.alloc", 1U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
                   REAPER_INTRINSIC_EFFECT_ALLOCATE | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
                   0U, &plan, &error) == REAPER_INTRINSIC_CAPABILITY_DENIED);
    assert(strcmp(error.message,
                  "the caller does not hold every required intrinsic capability") == 0);
    assert(resolve("mem.alloc", 1U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
                   REAPER_INTRINSIC_EFFECT_ALLOCATE,
                   REAPER_INTRINSIC_CAP_MEMORY_ALLOC,
                   &plan, &error) == REAPER_INTRINSIC_EFFECT_DENIED);
    assert(resolve("mem.alloc", 1U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
                   REAPER_INTRINSIC_EFFECT_ALLOCATE | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
                   REAPER_INTRINSIC_CAP_MEMORY_ALLOC,
                   &plan, &error) == REAPER_INTRINSIC_OK);
    assert(plan.backend == REAPER_INTRINSIC_BACKEND_PYTYLIKI);
    assert(plan.status == REAPER_INTRINSIC_STATUS_ADAPTER_REQUIRED);
    assert(strcmp(plan.lowering, "pytyliki.memory.allocate") == 0);
}

static void host_operations_route_through_existing_system_abi(void) {
    ReaperIntrinsicPlan plan;
    ReaperIntrinsicError error;
    assert(resolve("io.open", 2U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
                   REAPER_INTRINSIC_EFFECT_IO, REAPER_INTRINSIC_CAP_FS_HANDLE,
                   &plan, &error) == REAPER_INTRINSIC_OK);
    assert(plan.status == REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE);
    assert(plan.host_operation == REAPER_SYSTEM_FS_OPEN);
    assert(plan.backend == REAPER_INTRINSIC_BACKEND_SYSTEM_HOST);

    assert(resolve("process.spawn", 2U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
                   REAPER_INTRINSIC_EFFECT_PROCESS | REAPER_INTRINSIC_EFFECT_IO,
                   REAPER_INTRINSIC_CAP_PROCESS_CONTROL,
                   &plan, &error) == REAPER_INTRINSIC_OK);
    assert(plan.host_operation == REAPER_SYSTEM_PROCESS_SPAWN);

    assert(resolve("clock.now", 0U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
                   REAPER_INTRINSIC_EFFECT_CLOCK, REAPER_INTRINSIC_CAP_CLOCK,
                   &plan, &error) == REAPER_INTRINSIC_OK);
    assert(plan.host_operation == REAPER_SYSTEM_CLOCK_MONOTONIC_NS);
}

static void compiler_and_ir_intrinsics_validate_signatures(void) {
    ReaperIntrinsicPlan plan;
    ReaperIntrinsicError error;
    assert(resolve("type.sizeof", 0U, 1U, REAPER_INTRINSIC_TARGET_FREESTANDING,
                   0U, 0U, &plan, &error) == REAPER_INTRINSIC_OK);
    assert(plan.status == REAPER_INTRINSIC_STATUS_COMPTIME_CONTRACT);

    assert(resolve("type.sizeof", 1U, 0U, REAPER_INTRINSIC_TARGET_FREESTANDING,
                   0U, 0U, &plan, &error) == REAPER_INTRINSIC_VALUE_ARITY);
    assert(resolve("type.offsetof", 1U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
                   0U, 0U, &plan, &error) == REAPER_INTRINSIC_TYPE_ARITY);

    assert(resolve("flow.branch", 3U, 0U, REAPER_INTRINSIC_TARGET_WASM32,
                   0U, 0U, &plan, &error) == REAPER_INTRINSIC_OK);
    assert(strcmp(plan.lowering, "ir.branch") == 0);
    assert(resolve("flow.branch", 2U, 0U, REAPER_INTRINSIC_TARGET_WASM32,
                   0U, 0U, &plan, &error) == REAPER_INTRINSIC_VALUE_ARITY);
}

static void unsafe_and_target_boundaries_are_enforced(void) {
    ReaperIntrinsicPlan plan;
    ReaperIntrinsicError error;
    assert(resolve("unsafe.cast", 1U, 1U, REAPER_INTRINSIC_TARGET_HOSTED,
                   REAPER_INTRINSIC_EFFECT_UNSAFE, 0U,
                   &plan, &error) == REAPER_INTRINSIC_CAPABILITY_DENIED);
    assert(resolve("unsafe.cast", 1U, 1U, REAPER_INTRINSIC_TARGET_HOSTED,
                   REAPER_INTRINSIC_EFFECT_UNSAFE, REAPER_INTRINSIC_CAP_MEMORY_UNSAFE,
                   &plan, &error) == REAPER_INTRINSIC_OK);
    assert((plan.intrinsic->flags & REAPER_INTRINSIC_FLAG_UNSAFE) != 0U);

    assert(resolve("io.open", 2U, 0U, REAPER_INTRINSIC_TARGET_KERNEL,
                   REAPER_INTRINSIC_EFFECT_IO, REAPER_INTRINSIC_CAP_FS_HANDLE,
                   &plan, &error) == REAPER_INTRINSIC_TARGET_DENIED);
    assert(resolve("mem.mmap", 3U, 0U, REAPER_INTRINSIC_TARGET_WASM32,
                   REAPER_INTRINSIC_EFFECT_IO | REAPER_INTRINSIC_EFFECT_ALLOCATE |
                       REAPER_INTRINSIC_EFFECT_UNSAFE,
                   REAPER_INTRINSIC_CAP_MMAP | REAPER_INTRINSIC_CAP_MEMORY_UNSAFE,
                   &plan, &error) == REAPER_INTRINSIC_TARGET_DENIED);
}

static void volt15_uses_the_bounded_native_runtime_route(void) {
    ReaperIntrinsicPlan plan;
    ReaperIntrinsicError error;
    const uint64_t effects =
        REAPER_INTRINSIC_EFFECT_MEMORY_READ |
        REAPER_INTRINSIC_EFFECT_MEMORY_WRITE;

    assert(resolve("volt15.execute", 3U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
                   effects, REAPER_INTRINSIC_CAP_MEMORY_ACCESS,
                   &plan, &error) == REAPER_INTRINSIC_OK);
    assert(plan.intrinsic->id == REAPER_INTRINSIC_VOLT15_EXECUTE);
    assert(plan.backend == REAPER_INTRINSIC_BACKEND_RUNTIME);
    assert(plan.status == REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME);
    assert(plan.host_operation == REAPER_SYSTEM_OP_INVALID);
    assert(strcmp(plan.lowering, "runtime.reaper_volt15.execute.v1") == 0);

    assert(resolve("volt15.execute", 3U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
                   REAPER_INTRINSIC_EFFECT_MEMORY_READ,
                   REAPER_INTRINSIC_CAP_MEMORY_ACCESS,
                   &plan, &error) == REAPER_INTRINSIC_EFFECT_DENIED);
    assert(resolve("volt15.execute", 3U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
                   effects, 0U, &plan, &error) == REAPER_INTRINSIC_CAPABILITY_DENIED);
    assert(resolve("volt15.execute", 3U, 0U, REAPER_INTRINSIC_TARGET_WASM32,
                   effects, REAPER_INTRINSIC_CAP_MEMORY_ACCESS,
                   &plan, &error) == REAPER_INTRINSIC_TARGET_DENIED);
    assert(resolve("volt15.execute", 2U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
                   effects, REAPER_INTRINSIC_CAP_MEMORY_ACCESS,
                   &plan, &error) == REAPER_INTRINSIC_VALUE_ARITY);
}


typedef struct {
    const char *name;
    ReaperIntrinsicId id;
    size_t value_arguments;
    uint32_t target;
    uint64_t effects;
    uint64_t capabilities;
    const char *lowering;
} ConstructExpectation;

static void all_new_constructs_resolve_to_native_runtime(void) {
    static const ConstructExpectation expected[] = {
        {"construct.latch_gate", REAPER_INTRINSIC_CONSTRUCT_LATCH_GATE, 3U, REAPER_INTRINSIC_TARGET_HOSTED,
         REAPER_INTRINSIC_EFFECT_MEMORY_READ | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
         REAPER_INTRINSIC_CAP_MEMORY_ACCESS, "runtime.reaper_latch_gate_step.v1"},
        {"construct.weave_bus", REAPER_INTRINSIC_CONSTRUCT_WEAVE_BUS, 2U, REAPER_INTRINSIC_TARGET_HOSTED,
         REAPER_INTRINSIC_EFFECT_CHANNEL | REAPER_INTRINSIC_EFFECT_THREAD | REAPER_INTRINSIC_EFFECT_ATOMIC,
         REAPER_INTRINSIC_CAP_CHANNEL | REAPER_INTRINSIC_CAP_ATOMIC, "runtime.reaper_weave_bus_try_send.v1"},
        {"construct.shard_ring", REAPER_INTRINSIC_CONSTRUCT_SHARD_RING, 2U, REAPER_INTRINSIC_TARGET_HOSTED, 0U, 0U,
         "runtime.reaper_shard_ring_select.v1"},
        {"construct.pulse_clock", REAPER_INTRINSIC_CONSTRUCT_PULSE_CLOCK, 2U, REAPER_INTRINSIC_TARGET_HOSTED,
         REAPER_INTRINSIC_EFFECT_MEMORY_READ | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
         REAPER_INTRINSIC_CAP_MEMORY_ACCESS, "runtime.reaper_pulse_clock_advance.v1"},
        {"construct.lens_mask", REAPER_INTRINSIC_CONSTRUCT_LENS_MASK, 2U, REAPER_INTRINSIC_TARGET_HOSTED, 0U, 0U,
         "runtime.reaper_lens_mask_intersect.v1"},
        {"construct.vault_slot", REAPER_INTRINSIC_CONSTRUCT_VAULT_SLOT, 2U, REAPER_INTRINSIC_TARGET_HOSTED,
         REAPER_INTRINSIC_EFFECT_MEMORY_READ | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE |
             REAPER_INTRINSIC_EFFECT_SERIALIZE,
         REAPER_INTRINSIC_CAP_MEMORY_ACCESS | REAPER_INTRINSIC_CAP_SERIALIZE,
         "runtime.reaper_vault_slot_save.v1"},
        {"construct.mesh_grid", REAPER_INTRINSIC_CONSTRUCT_MESH_GRID, 3U, REAPER_INTRINSIC_TARGET_HOSTED, 0U, 0U,
         "runtime.reaper_mesh_grid_snap.v1"},
        {"construct.coil_queue", REAPER_INTRINSIC_CONSTRUCT_COIL_QUEUE, 2U, REAPER_INTRINSIC_TARGET_HOSTED,
         REAPER_INTRINSIC_EFFECT_MEMORY_READ | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
         REAPER_INTRINSIC_CAP_MEMORY_ACCESS, "runtime.reaper_coil_queue_push.v1"},
        {"construct.prism_token", REAPER_INTRINSIC_CONSTRUCT_PRISM_TOKEN, 2U, REAPER_INTRINSIC_TARGET_HOSTED, 0U, 0U,
         "runtime.reaper_prism_token_make.v1"},
        {"construct.fork_guard", REAPER_INTRINSIC_CONSTRUCT_FORK_GUARD, 2U, REAPER_INTRINSIC_TARGET_HOSTED,
         REAPER_INTRINSIC_EFFECT_SYNC | REAPER_INTRINSIC_EFFECT_THREAD | REAPER_INTRINSIC_EFFECT_ATOMIC,
         REAPER_INTRINSIC_CAP_SYNC | REAPER_INTRINSIC_CAP_ATOMIC, "runtime.reaper_fork_guard_arrive.v1"},
        {"construct.drift_clamp", REAPER_INTRINSIC_CONSTRUCT_DRIFT_CLAMP, 3U, REAPER_INTRINSIC_TARGET_HOSTED, 0U, 0U,
         "runtime.reaper_drift_clamp_i64.v1"},
        {"construct.tape_frame", REAPER_INTRINSIC_CONSTRUCT_TAPE_FRAME, 2U, REAPER_INTRINSIC_TARGET_HOSTED,
         REAPER_INTRINSIC_EFFECT_MEMORY_READ | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
         REAPER_INTRINSIC_CAP_MEMORY_ACCESS, "runtime.reaper_tape_frame_record.v1"},
        {"construct.flux_bridge", REAPER_INTRINSIC_CONSTRUCT_FLUX_BRIDGE, 1U, REAPER_INTRINSIC_TARGET_FREESTANDING,
         0U, 0U, "runtime.reaper_flux_bridge_lower.v1"},
        {"construct.snap_ruler", REAPER_INTRINSIC_CONSTRUCT_SNAP_RULER, 3U, REAPER_INTRINSIC_TARGET_HOSTED, 0U, 0U,
         "runtime.reaper_snap_ruler_snap.v1"},
        {"construct.void_sink", REAPER_INTRINSIC_CONSTRUCT_VOID_SINK, 2U, REAPER_INTRINSIC_TARGET_HOSTED,
         REAPER_INTRINSIC_EFFECT_MEMORY_READ | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
         REAPER_INTRINSIC_CAP_MEMORY_ACCESS, "runtime.reaper_void_sink_accept.v1"}
    };
    size_t index;
    for (index = 0U; index < sizeof expected / sizeof expected[0]; ++index) {
        ReaperIntrinsicPlan plan;
        ReaperIntrinsicError error;
        assert(resolve(expected[index].name, expected[index].value_arguments, 0U,
                       expected[index].target, expected[index].effects,
                       expected[index].capabilities, &plan, &error) == REAPER_INTRINSIC_OK);
        assert(plan.intrinsic->id == expected[index].id);
        assert(plan.backend == REAPER_INTRINSIC_BACKEND_RUNTIME);
        assert(plan.status == REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME);
        assert(plan.host_operation == REAPER_SYSTEM_OP_INVALID);
        assert(plan.required_effects == expected[index].effects);
        assert(plan.required_capabilities == expected[index].capabilities);
        assert(strcmp(plan.lowering, expected[index].lowering) == 0);
        assert(reaper_intrinsic_find(expected[index].name) == plan.intrinsic);
    }
    {
        ReaperIntrinsicPlan plan;
        ReaperIntrinsicError error;
        const uint64_t bus_effects =
            REAPER_INTRINSIC_EFFECT_CHANNEL | REAPER_INTRINSIC_EFFECT_THREAD |
            REAPER_INTRINSIC_EFFECT_ATOMIC;
        assert(resolve("construct.weave_bus", 2U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
                       0U, REAPER_INTRINSIC_CAP_CHANNEL | REAPER_INTRINSIC_CAP_ATOMIC,
                       &plan, &error) == REAPER_INTRINSIC_EFFECT_DENIED);
        assert(resolve("construct.weave_bus", 2U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
                       bus_effects, 0U, &plan, &error) == REAPER_INTRINSIC_CAPABILITY_DENIED);
        assert(resolve("construct.weave_bus", 1U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
                       bus_effects, REAPER_INTRINSIC_CAP_CHANNEL | REAPER_INTRINSIC_CAP_ATOMIC,
                       &plan, &error) == REAPER_INTRINSIC_VALUE_ARITY);
    }
}

static void metadata_and_result_names_are_stable(void) {
    assert(strcmp(reaper_intrinsic_domain_name(REAPER_INTRINSIC_DOMAIN_MEMORY),
                  "memory") == 0);
    assert(strcmp(reaper_intrinsic_backend_name(REAPER_INTRINSIC_BACKEND_PYTYLIKI),
                  "pytyliki") == 0);
    assert(strcmp(reaper_intrinsic_status_name(REAPER_INTRINSIC_STATUS_NOT_IMPLEMENTED),
                  "not-implemented") == 0);
    assert(strcmp(reaper_intrinsic_status_name(REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME),
                  "native-runtime") == 0);
    assert(strcmp(reaper_intrinsic_domain_name(REAPER_INTRINSIC_DOMAIN_PRESENTATION),
                  "presentation") == 0);
    assert(strcmp(reaper_intrinsic_result_name(REAPER_INTRINSIC_EFFECT_DENIED),
                  "effect-denied") == 0);
}

int main(void) {
    catalogue_is_complete_and_stable();
    memory_intrinsics_require_explicit_authority();
    host_operations_route_through_existing_system_abi();
    compiler_and_ir_intrinsics_validate_signatures();
    unsafe_and_target_boundaries_are_enforced();
    volt15_uses_the_bounded_native_runtime_route();
    metadata_and_result_names_are_stable();
    all_new_constructs_resolve_to_native_runtime();
    puts("native intrinsic backend tests: 8 groups passed (66 intrinsics)");
    return 0;
}
