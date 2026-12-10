#include "reaper/effect_analysis.h"
#include <stdio.h>
#include <string.h>
#define REAPER_EFFECT_KNOWN_MASK ((UINT64_C(1) << 23u) - UINT64_C(1))
static ReaperEffectStatus fail(ReaperEffectError *error, ReaperEffectStatus status,
                               uint32_t function_id, size_t item_index,
                               uint64_t effect_bits, const char *message) {
    if (error != NULL) {
        error->status = status;
        error->function_id = function_id;
        error->item_index = item_index;
        error->effect_bits = effect_bits;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return status;
}
static size_t find_function(const ReaperEffectFunction *functions,
                            size_t count, uint32_t id) {
    size_t index;
    for (index = 0u; index < count; ++index)
        if (functions[index].id == id) return index;
    return SIZE_MAX;
}
ReaperEffectStatus reaper_effect_analyze(
    const ReaperEffectFunction *functions, size_t function_count,
    const ReaperEffectCall *calls, size_t call_count,
    const ReaperEffectPolicy *policy,
    ReaperEffectSummary *summaries, size_t summary_capacity,
    ReaperEffectError *error) {
    uint16_t call_targets[REAPER_EFFECT_ANALYSIS_MAX_CALLS];
    size_t index, round;
    int changed;
    if (error != NULL) memset(error, 0, sizeof(*error));
    if (function_count > REAPER_EFFECT_ANALYSIS_MAX_FUNCTIONS ||
        call_count > REAPER_EFFECT_ANALYSIS_MAX_CALLS)
        return fail(error, REAPER_EFFECT_LIMIT_EXCEEDED, 0u, 0u, 0u,
                    "call graph exceeds its configured limits");
    if ((function_count != 0u &&
         (functions == NULL || summaries == NULL || summary_capacity < function_count)) ||
        (call_count != 0u && calls == NULL) || policy == NULL ||
        policy->require_explicit_declarations > 1u ||
        (policy->allowed_effects & ~REAPER_EFFECT_KNOWN_MASK) != 0u ||
        (policy->denied_effects & ~REAPER_EFFECT_KNOWN_MASK) != 0u)
        return fail(error, REAPER_EFFECT_INVALID_ARGUMENT, 0u, 0u, 0u,
                    "invalid arrays, capacity or effect policy");
    if (function_count == 0u && call_count != 0u)
        return fail(error, REAPER_EFFECT_INVALID_ARGUMENT, 0u, 0u, 0u,
                    "calls cannot exist without functions");
    for (index = 0u; index < function_count; ++index) {
        const ReaperEffectFunction *function = &functions[index];
        size_t other;
        if (function->id == 0u || function->name == NULL || function->name[0] == '\0' ||
            function->has_effect_declaration > 1u ||
            (function->local_effects & ~REAPER_EFFECT_KNOWN_MASK) != 0u ||
            (function->declared_effects & ~REAPER_EFFECT_KNOWN_MASK) != 0u ||
            (size_t)function->first_call > call_count ||
            (size_t)function->call_count > call_count - (size_t)function->first_call)
            return fail(error, REAPER_EFFECT_INVALID_ARGUMENT, function->id, index, 0u,
                        "function record is malformed or references calls out of range");
        for (other = 0u; other < index; ++other)
            if (functions[other].id == function->id)
                return fail(error, REAPER_EFFECT_DUPLICATE_FUNCTION, function->id,
                            index, 0u, "function ID is duplicated");
        if (policy->require_explicit_declarations != 0u &&
            function->has_effect_declaration == 0u)
            return fail(error, REAPER_EFFECT_MISSING_DECLARATION, function->id,
                        index, 0u, "function is missing an explicit effect declaration");
        summaries[index].function_id = function->id;
        summaries[index].reserved = 0u;
        summaries[index].inferred_effects = function->local_effects;
    }
    for (index = 0u; index < function_count; ++index) {
        const ReaperEffectFunction *function = &functions[index];
        size_t call_index;
        for (call_index = function->first_call;
             call_index < (size_t)function->first_call + function->call_count;
             ++call_index)
            const size_t callee_index = find_function(
                functions, function_count, calls[call_index].callee_function_id);
            if (callee_index == SIZE_MAX)
                return fail(error, REAPER_EFFECT_UNKNOWN_CALLEE, function->id,
                            call_index, 0u, "call target does not exist in this module");
            call_targets[call_index] = (uint16_t)callee_index;
    }
    for (round = 0u; round <= function_count; ++round) {
        changed = 0;
        for (index = 0u; index < function_count; ++index) {
            const ReaperEffectFunction *function = &functions[index];
            uint64_t inferred = function->local_effects;
            size_t call_index;
            for (call_index = function->first_call;
                 call_index < (size_t)function->first_call + function->call_count;
                 ++call_index) {
                const size_t callee_index = (size_t)call_targets[call_index];
                inferred |= summaries[callee_index].inferred_effects;
            }
            if (inferred != summaries[index].inferred_effects) {
                summaries[index].inferred_effects = inferred;
                changed = 1;
            }
        }
        if (changed == 0) break;
    }
    if (changed != 0)
        return fail(error, REAPER_EFFECT_LIMIT_EXCEEDED, 0u, 0u, 0u,
                    "effect propagation did not reach a fixed point within the graph bound");
    for (index = 0u; index < function_count; ++index) {
        const ReaperEffectFunction *function = &functions[index];
        const uint64_t inferred = summaries[index].inferred_effects;
        if (function->has_effect_declaration != 0u) {
            const uint64_t undeclared = inferred & ~function->declared_effects;
            if (undeclared != 0u)
                return fail(error, REAPER_EFFECT_DECLARATION_MISMATCH, function->id,
                            index, undeclared,
                            "inferred effects exceed the function declaration");
        }
        if ((inferred & policy->denied_effects) != 0u ||
            (inferred & ~policy->allowed_effects) != 0u) {
            const uint64_t denied =
                (inferred & policy->denied_effects) | (inferred & ~policy->allowed_effects);
            return fail(error, REAPER_EFFECT_POLICY_DENIED, function->id,
                        index, denied, "function requires an effect denied by policy");
        }
    }
    return REAPER_EFFECT_OK;
}
const char *reaper_effect_status_name(ReaperEffectStatus status) {
    switch (status) {
        case REAPER_EFFECT_OK: return "ok";
        case REAPER_EFFECT_INVALID_ARGUMENT: return "invalid argument";
        case REAPER_EFFECT_LIMIT_EXCEEDED: return "limit exceeded";
        case REAPER_EFFECT_DUPLICATE_FUNCTION: return "duplicate function";
        case REAPER_EFFECT_UNKNOWN_CALLEE: return "unknown callee";
        case REAPER_EFFECT_MISSING_DECLARATION: return "missing effect declaration";
        case REAPER_EFFECT_DECLARATION_MISMATCH: return "effect declaration mismatch";
        case REAPER_EFFECT_POLICY_DENIED: return "effect denied by policy";
        default: return "unknown effect analysis status";
    }
}
