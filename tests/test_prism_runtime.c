#include "reaper/prism_runtime.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int value;
    size_t trace_count;
    size_t fallback_traces;
} Fixture;

static int capture(void *context, uint8_t *buffer, size_t capacity, size_t *written) {
    Fixture *fixture = (Fixture *)context;
    if (capacity < sizeof fixture->value || written == NULL) {
        return -1;
    }
    (void)memcpy(buffer, &fixture->value, sizeof fixture->value);
    *written = sizeof fixture->value;
    return 0;
}

static int restore(void *context, const uint8_t *snapshot, size_t length) {
    Fixture *fixture = (Fixture *)context;
    if (snapshot == NULL || length != sizeof fixture->value) {
        return -1;
    }
    (void)memcpy(&fixture->value, snapshot, sizeof fixture->value);
    return 0;
}

static int verify_non_decreasing(void *context, const uint8_t *baseline, size_t length) {
    Fixture *fixture = (Fixture *)context;
    int initial = 0;
    if (baseline == NULL || length != sizeof initial) {
        return -1;
    }
    (void)memcpy(&initial, baseline, sizeof initial);
    return fixture->value < initial ? -1 : 0;
}

static void trace_step(
    void *context,
    const char *id,
    size_t index,
    reaper_prism_status_t status,
    uint32_t used_fallback
) {
    Fixture *fixture = (Fixture *)context;
    assert(id != NULL && id[0] != '\0');
    assert(index < REAPER_PRISM_MAX_STEPS);
    assert(status <= REAPER_PRISM_TRACE_REQUIRED);
    ++fixture->trace_count;
    if (used_fallback != 0U) {
        ++fixture->fallback_traces;
    }
}

static int add_one(void *context, void *user_data) {
    Fixture *fixture = (Fixture *)context;
    const int amount = user_data != NULL ? *(const int *)user_data : 1;
    fixture->value += amount;
    return 0;
}

static int fail_after_mutation(void *context, void *user_data) {
    Fixture *fixture = (Fixture *)context;
    (void)user_data;
    fixture->value = -100;
    return -1;
}

static int fail_without_fallback(void *context, void *user_data) {
    Fixture *fixture = (Fixture *)context;
    (void)user_data;
    fixture->value += 100;
    return -1;
}

static void initialize_plan(
    reaper_prism_plan_v1_t *plan,
    reaper_prism_osnova_v1_t *osnova,
    reaper_prism_vtoraya_v1_t *vtoraya,
    const char *const *ordered,
    size_t ordered_count,
    uint8_t *checkpoint,
    size_t checkpoint_capacity,
    uint8_t *step_checkpoint,
    size_t step_checkpoint_capacity,
    const reaper_prism_capability_v1_t *capabilities,
    size_t capability_count
) {
    *osnova = (reaper_prism_osnova_v1_t){
        (uint32_t)sizeof(*osnova),
        REAPER_PRISM_RUNTIME_ABI_VERSION,
        REAPER_PRISM_INVARIANT_NON_DESTRUCTIVE |
            REAPER_PRISM_INVARIANT_DETERMINISTIC_ORDER |
            REAPER_PRISM_INVARIANT_TRACEABLE_STEPS |
            REAPER_PRISM_INVARIANT_VERIFY_EACH_STEP,
        REAPER_PRISM_MAX_STEPS,
        checkpoint,
        checkpoint_capacity,
        step_checkpoint,
        step_checkpoint_capacity,
        capture,
        restore,
        verify_non_decreasing,
        trace_step
    };
    *vtoraya = (reaper_prism_vtoraya_v1_t){
        (uint32_t)sizeof(*vtoraya),
        REAPER_PRISM_RUNTIME_ABI_VERSION,
        capabilities,
        capability_count
    };
    *plan = (reaper_prism_plan_v1_t){
        (uint32_t)sizeof(*plan),
        REAPER_PRISM_RUNTIME_ABI_VERSION,
        osnova,
        vtoraya,
        ordered,
        ordered_count
    };
}

static void test_ordered_execution_and_fallback(void) {
    Fixture fixture = {10, 0U, 0U};
    uint8_t checkpoint[sizeof(int)];
    uint8_t step_checkpoint[sizeof(int)];
    const int one = 1;
    const int ten = 10;
    reaper_prism_capability_v1_t capabilities[] = {
        {(uint32_t)sizeof(reaper_prism_capability_v1_t), 1U,
         "increment", add_one, NULL, (void *)&one},
        {(uint32_t)sizeof(reaper_prism_capability_v1_t), 1U,
         "recover", fail_after_mutation, add_one, (void *)&ten}
    };
    const char *ordered[] = {"increment", "recover"};
    reaper_prism_osnova_v1_t osnova;
    reaper_prism_vtoraya_v1_t vtoraya;
    reaper_prism_plan_v1_t plan;
    reaper_prism_result_v1_t result = {
        (uint32_t)sizeof(result), REAPER_PRISM_RUNTIME_ABI_VERSION,
        REAPER_PRISM_INVALID_ARGUMENT, 0U, SIZE_MAX, 0U, 0U
    };
    initialize_plan(&plan, &osnova, &vtoraya, ordered, 2U, checkpoint,
                    sizeof checkpoint, step_checkpoint, sizeof step_checkpoint, capabilities, 2U);

    assert(reaper_prism_execute_v1(&plan, &fixture, &result) == REAPER_PRISM_OK);
    assert(fixture.value == 21);
    assert(result.completed_steps == 2U);
    assert(result.used_fallback_count == 1U);
    assert(result.rolled_back == 0U);
    assert(fixture.trace_count == 2U);
    assert(fixture.fallback_traces == 1U);
    assert(strcmp(reaper_prism_status_name(result.status), "ok") == 0);
}

static void test_failed_step_restores_osnova_checkpoint(void) {
    Fixture fixture = {25, 0U, 0U};
    uint8_t checkpoint[sizeof(int)];
    uint8_t step_checkpoint[sizeof(int)];
    reaper_prism_capability_v1_t capabilities[] = {
        {(uint32_t)sizeof(reaper_prism_capability_v1_t), 1U,
         "increment", add_one, NULL, NULL},
        {(uint32_t)sizeof(reaper_prism_capability_v1_t), 1U,
         "fail", fail_without_fallback, NULL, NULL}
    };
    const char *ordered[] = {"increment", "fail"};
    reaper_prism_osnova_v1_t osnova;
    reaper_prism_vtoraya_v1_t vtoraya;
    reaper_prism_plan_v1_t plan;
    reaper_prism_result_v1_t result = {
        (uint32_t)sizeof(result), REAPER_PRISM_RUNTIME_ABI_VERSION,
        REAPER_PRISM_INVALID_ARGUMENT, 0U, SIZE_MAX, 0U, 0U
    };
    initialize_plan(&plan, &osnova, &vtoraya, ordered, 2U, checkpoint,
                    sizeof checkpoint, step_checkpoint, sizeof step_checkpoint, capabilities, 2U);

    assert(reaper_prism_execute_v1(&plan, &fixture, &result) ==
           REAPER_PRISM_STEP_FAILED);
    assert(fixture.value == 25);
    assert(result.failed_step_index == 1U);
    assert(result.completed_steps == 1U);
    assert(result.rolled_back == 1U);
    assert(fixture.trace_count == 2U);
}

static void test_duplicate_and_unknown_plan_entries_are_rejected_before_capture(void) {
    Fixture fixture = {4, 0U, 0U};
    uint8_t checkpoint[sizeof(int)];
    uint8_t step_checkpoint[sizeof(int)];
    reaper_prism_capability_v1_t capabilities[] = {
        {(uint32_t)sizeof(reaper_prism_capability_v1_t), 1U,
         "increment", add_one, NULL, NULL}
    };
    const char *duplicates[] = {"increment", "increment"};
    reaper_prism_osnova_v1_t osnova;
    reaper_prism_vtoraya_v1_t vtoraya;
    reaper_prism_plan_v1_t plan;
    reaper_prism_result_v1_t result = {
        (uint32_t)sizeof(result), REAPER_PRISM_RUNTIME_ABI_VERSION,
        REAPER_PRISM_INVALID_ARGUMENT, 0U, SIZE_MAX, 0U, 0U
    };
    initialize_plan(&plan, &osnova, &vtoraya, duplicates, 2U, checkpoint,
                    sizeof checkpoint, step_checkpoint, sizeof step_checkpoint, capabilities, 1U);

    assert(reaper_prism_execute_v1(&plan, &fixture, &result) ==
           REAPER_PRISM_DUPLICATE_CAPABILITY);
    assert(fixture.value == 4);
    assert(fixture.trace_count == 0U);

    const char *unknown[] = {"missing"};
    plan.ordered_capabilities = unknown;
    plan.ordered_capability_count = 1U;
    assert(reaper_prism_execute_v1(&plan, &fixture, &result) ==
           REAPER_PRISM_CAPABILITY_NOT_FOUND);
    assert(fixture.value == 4);
}

static void test_limits_and_required_trace_callback_are_enforced(void) {
    Fixture fixture = {7, 0U, 0U};
    uint8_t checkpoint[sizeof(int)];
    uint8_t step_checkpoint[sizeof(int)];
    reaper_prism_capability_v1_t capabilities[] = {
        {(uint32_t)sizeof(reaper_prism_capability_v1_t), 1U,
         "increment", add_one, add_one, NULL}
    };
    const char *ordered[] = {"increment"};
    reaper_prism_osnova_v1_t osnova;
    reaper_prism_vtoraya_v1_t vtoraya;
    reaper_prism_plan_v1_t plan;
    reaper_prism_result_v1_t result = {
        (uint32_t)sizeof(result), REAPER_PRISM_RUNTIME_ABI_VERSION,
        REAPER_PRISM_INVALID_ARGUMENT, 0U, SIZE_MAX, 0U, 0U
    };
    initialize_plan(&plan, &osnova, &vtoraya, ordered, 1U, checkpoint,
                    sizeof checkpoint, step_checkpoint, sizeof step_checkpoint, capabilities, 1U);

    osnova.max_steps = REAPER_PRISM_MAX_STEPS + 1U;
    assert(reaper_prism_execute_v1(&plan, &fixture, &result) ==
           REAPER_PRISM_LIMIT_EXCEEDED);

    osnova.max_steps = REAPER_PRISM_MAX_STEPS;
    osnova.trace = trace_step;
    osnova.step_buffer = NULL;
    osnova.step_capacity = 0U;
    assert(reaper_prism_execute_v1(&plan, &fixture, &result) ==
           REAPER_PRISM_INVALID_ARGUMENT);

    osnova.step_buffer = step_checkpoint;
    osnova.step_capacity = sizeof step_checkpoint;
    osnova.checkpoint_buffer = step_checkpoint;
    assert(reaper_prism_execute_v1(&plan, &fixture, &result) ==
           REAPER_PRISM_INVALID_ARGUMENT);
    osnova.checkpoint_buffer = checkpoint;

    osnova.trace = NULL;
    assert(reaper_prism_execute_v1(&plan, &fixture, &result) ==
           REAPER_PRISM_TRACE_REQUIRED);
    assert(fixture.value == 7);
}

int main(void) {
    test_ordered_execution_and_fallback();
    test_failed_step_restores_osnova_checkpoint();
    test_duplicate_and_unknown_plan_entries_are_rejected_before_capture();
    test_limits_and_required_trace_callback_are_enforced();
    puts("dual-anchor Prism native runtime tests passed");
    return 0;
}
