#include "reaper/effect_analysis.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
static void test_transitive_effects_and_recursive_graph(void) {
    const ReaperEffectFunction functions[] = {
        {1u, "read_config", REAPER_SYSTEM_EFFECT_FILESYSTEM_READ,
         REAPER_SYSTEM_EFFECT_FILESYSTEM_READ, 0u, 0u, 1u, {0u}},
        {2u, "load_profile", 0u,
         REAPER_SYSTEM_EFFECT_FILESYSTEM_READ | REAPER_SYSTEM_EFFECT_PROCESS_CONTROL,
         0u, 1u, 1u, {0u}},
        {3u, "start_session", REAPER_SYSTEM_EFFECT_PROCESS_CONTROL,
         REAPER_SYSTEM_EFFECT_FILESYSTEM_READ | REAPER_SYSTEM_EFFECT_PROCESS_CONTROL,
         1u, 2u, 1u, {0u}}
    };
    const ReaperEffectCall calls[] = {{1u}, {2u}, {3u}};
    const ReaperEffectPolicy policy = {
        REAPER_SYSTEM_EFFECT_FILESYSTEM_READ | REAPER_SYSTEM_EFFECT_PROCESS_CONTROL,
        0u, 1u, {0u}
    };
    ReaperEffectSummary summaries[3];
    ReaperEffectError error;
    assert(reaper_effect_analyze(functions, 3u, calls, 3u, &policy,
        summaries, 3u, &error) == REAPER_EFFECT_OK);
    assert(summaries[0].inferred_effects == REAPER_SYSTEM_EFFECT_FILESYSTEM_READ);
    assert(summaries[1].inferred_effects == REAPER_SYSTEM_EFFECT_FILESYSTEM_READ);
    assert(summaries[2].inferred_effects ==
        (REAPER_SYSTEM_EFFECT_FILESYSTEM_READ | REAPER_SYSTEM_EFFECT_PROCESS_CONTROL));
}
static void test_declaration_and_policy_fail_closed(void) {
    ReaperEffectFunction function = {
        10u, "load_module", REAPER_SYSTEM_EFFECT_DRIVER_CONTROL,
        REAPER_SYSTEM_EFFECT_FILESYSTEM_READ, 0u, 0u, 1u, {0u}
    };
    ReaperEffectPolicy policy = {(UINT64_C(1) << 23u) - 1u, 0u, 1u, {0u}};
    ReaperEffectSummary summary;
    ReaperEffectError error;
    assert(reaper_effect_analyze(&function, 1u, NULL, 0u, &policy,
        &summary, 1u, &error) == REAPER_EFFECT_DECLARATION_MISMATCH);
    assert(error.function_id == 10u);
    assert(error.effect_bits == REAPER_SYSTEM_EFFECT_DRIVER_CONTROL);
    function.declared_effects = REAPER_SYSTEM_EFFECT_DRIVER_CONTROL;
    policy.denied_effects = REAPER_SYSTEM_EFFECT_DRIVER_CONTROL;
    assert(reaper_effect_analyze(&function, 1u, NULL, 0u, &policy,
        &summary, 1u, &error) == REAPER_EFFECT_POLICY_DENIED);
}
static void test_rejects_malformed_graph(void) {
    ReaperEffectFunction function = {1u, "entry", 0u, 0u, 0u, 1u, 1u, {0u}};
    ReaperEffectCall call = {999u};
    ReaperEffectPolicy policy = {(UINT64_C(1) << 23u) - 1u, 0u, 0u, {0u}};
    ReaperEffectSummary summary;
    ReaperEffectError error;
    assert(reaper_effect_analyze(&function, 1u, &call, 1u, &policy,
        &summary, 1u, &error) == REAPER_EFFECT_UNKNOWN_CALLEE);
    call.callee_function_id = 1u;
    function.has_effect_declaration = 2u;
    assert(reaper_effect_analyze(&function, 1u, &call, 1u, &policy,
        &summary, 1u, &error) == REAPER_EFFECT_INVALID_ARGUMENT);
    assert(strcmp(reaper_effect_status_name(REAPER_EFFECT_OK), "ok") == 0);
}
int main(void) {
    test_transitive_effects_and_recursive_graph();
    test_declaration_and_policy_fail_closed();
    test_rejects_malformed_graph();
    return 0;
}
