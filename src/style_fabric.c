#include "reaper/style_fabric.h"

#include <string.h>

static const ReaperStyleDescriptor STYLES[] = {
    {"MORPH", "Morphological Programming", "FlowIR.TypedTransform", REAPER_STYLE_CAP_GRAMMAR_TRANSFORM},
    {"RAIL", "Pipeline Programming", "FlowIR.DataflowGraph", REAPER_STYLE_CAP_DATAFLOW},
    {"THEATRE", "Scenario Programming", "FlowIR.StateMachine", REAPER_STYLE_CAP_STATE_MACHINE},
    {"PULSE", "Reactive Programming", "FlowIR.ReactiveGraph", REAPER_STYLE_CAP_REACTIVE},
    {"FORGE", "Systems Programming", "FlowIR.MachineOperation", REAPER_STYLE_CAP_MACHINE},
    {"CONTRACT", "Contract Programming", "FlowIR.VerificationContract", REAPER_STYLE_CAP_CONTRACT},
    {"QUERY", "Declarative Query Programming", "FlowIR.RelationalPlan", REAPER_STYLE_CAP_QUERY},
    {"PARALLEL", "Parallel Programming", "FlowIR.TaskGraph", REAPER_STYLE_CAP_PARALLEL},
    {"PROOF", "Proof-Oriented Programming", "FlowIR.VerificationCondition", REAPER_STYLE_CAP_PROOF},
    {"LENS", "Structured Transformation Programming", "FlowIR.StructuredTransform", REAPER_STYLE_CAP_STRUCTURAL},
    {"CANVAS", "Declarative Interface Programming", "FlowIR.ComponentTree", REAPER_STYLE_CAP_COMPONENT}
};

static void set_error(ReaperStyleError *error, ReaperStyleErrorCode code,
                      size_t index, const char *message) {
    if (error != NULL) {
        error->code = code;
        error->item_index = index;
        error->message = message;
    }
}

size_t reaper_style_fabric_count(void) {
    return sizeof STYLES / sizeof STYLES[0];
}

const ReaperStyleDescriptor *reaper_style_fabric_at(size_t index) {
    return index < reaper_style_fabric_count() ? &STYLES[index] : NULL;
}

const ReaperStyleDescriptor *reaper_style_fabric_find(const char *style_id) {
    if (style_id == NULL || style_id[0] == '\0') {
        return NULL;
    }
    for (size_t index = 0u; index < reaper_style_fabric_count(); ++index) {
        if (strcmp(STYLES[index].id, style_id) == 0) {
            return &STYLES[index];
        }
    }
    return NULL;
}

int reaper_style_fabric_validate_selection(
    const char *const *enabled_ids,
    size_t enabled_count,
    const char *default_style_id,
    ReaperStyleError *error
) {
    set_error(error, REAPER_STYLE_OK, 0u, "ok");
    if (enabled_ids == NULL || default_style_id == NULL || default_style_id[0] == '\0') {
        set_error(error, REAPER_STYLE_INVALID_ARGUMENT, 0u, "enabled IDs and a default are required");
        return 0;
    }
    if (enabled_count == 0u) {
        set_error(error, REAPER_STYLE_EMPTY_SELECTION, 0u, "at least one style must be enabled");
        return 0;
    }
    if (enabled_count > reaper_style_fabric_count()) {
        set_error(error, REAPER_STYLE_TOO_MANY_ENABLED, enabled_count, "enabled style count exceeds catalogue");
        return 0;
    }

    int default_is_enabled = 0;
    for (size_t index = 0u; index < enabled_count; ++index) {
        const char *style_id = enabled_ids[index];
        if (style_id == NULL || reaper_style_fabric_find(style_id) == NULL) {
            set_error(error, REAPER_STYLE_UNKNOWN_ID, index, "enabled style ID is not registered");
            return 0;
        }
        for (size_t earlier = 0u; earlier < index; ++earlier) {
            if (strcmp(enabled_ids[earlier], style_id) == 0) {
                set_error(error, REAPER_STYLE_DUPLICATE_ID, index, "style ID appears more than once");
                return 0;
            }
        }
        if (strcmp(default_style_id, style_id) == 0) {
            default_is_enabled = 1;
        }
    }
    if (reaper_style_fabric_find(default_style_id) == NULL) {
        set_error(error, REAPER_STYLE_UNKNOWN_ID, enabled_count, "default style ID is not registered");
        return 0;
    }
    if (!default_is_enabled) {
        set_error(error, REAPER_STYLE_DEFAULT_NOT_ENABLED, enabled_count, "default style must be enabled");
        return 0;
    }
    set_error(error, REAPER_STYLE_OK, 0u, "ok");
    return 1;
}
