#include "ivhs_framework_scale3.h"

#include <string.h>

static int valid_id(const char *value)
{
    size_t i;
    if (value == NULL || value[0] == '\0') return 0;
    for (i = 0u; value[i] != '\0'; ++i) {
        const unsigned char ch = (unsigned char)value[i];
        if (!((ch >= 'a' && ch <= 'z') ||
              (ch >= '0' && ch <= '9') ||
              ch == '.' || ch == '-' || ch == '_')) return 0;
        if (i >= 63u) return 0;
    }
    return value[0] != '.' && value[0] != '-' &&
           value[0] != '_' && value[i - 1u] != '.';
}

static int valid_version(const char *value)
{
    size_t i;
    unsigned int components = 0u;
    size_t digits = 0u;
    if (value == NULL || value[0] == '\0') return 0;
    for (i = 0u;; ++i) {
        const char ch = value[i];
        if (ch >= '0' && ch <= '9') {
            if (digits == 0u && ch == '0' && value[i + 1u] >= '0' &&
                value[i + 1u] <= '9') return 0;
            ++digits;
        } else if (ch == '.' || ch == '\0') {
            if (digits == 0u) return 0;
            ++components;
            digits = 0u;
            if (ch == '\0') break;
        } else {
            return 0;
        }
    }
    return components == 3u;
}

static size_t find_id(const IvhsFw3Descriptor *items, size_t count,
                      const char *id)
{
    size_t i;
    for (i = 0u; i < count; ++i) {
        if (strcmp(items[i].id, id) == 0) return i;
    }
    return count;
}

IvhsFw3Result ivhs_fw3_validate(const IvhsFw3Descriptor *items, size_t count)
{
    size_t i;
    if (items == NULL || count == 0u || count > IVHS_FW3_MAX_FRAMEWORKS) {
        return IVHS_FW3_INVALID_ARGUMENT;
    }
    for (i = 0u; i < count; ++i) {
        size_t j;
        const IvhsFw3Descriptor *item = &items[i];
        if (!valid_id(item->id) || !valid_version(item->version) ||
            !valid_id(item->domain) ||
            item->dependency_count > IVHS_FW3_MAX_DEPENDENCIES ||
            item->capability_count > IVHS_FW3_MAX_CAPABILITIES ||
            (item->dependency_count > 0u && item->dependencies == NULL) ||
            (item->capability_count > 0u && item->capabilities == NULL)) {
            return IVHS_FW3_INVALID_MANIFEST;
        }
        for (j = 0u; j < i; ++j) {
            if (strcmp(item->id, items[j].id) == 0) {
                return IVHS_FW3_DUPLICATE_ID;
            }
        }
        for (j = 0u; j < item->dependency_count; ++j) {
            size_t k;
            if (!valid_id(item->dependencies[j]) ||
                strcmp(item->id, item->dependencies[j]) == 0 ||
                find_id(items, count, item->dependencies[j]) == count) {
                return IVHS_FW3_MISSING_DEPENDENCY;
            }
            for (k = 0u; k < j; ++k) {
                if (strcmp(item->dependencies[j], item->dependencies[k]) == 0) {
                    return IVHS_FW3_INVALID_MANIFEST;
                }
            }
        }
        for (j = 0u; j < item->capability_count; ++j) {
            size_t k;
            if (!valid_id(item->capabilities[j])) {
                return IVHS_FW3_INVALID_MANIFEST;
            }
            for (k = 0u; k < j; ++k) {
                if (strcmp(item->capabilities[j], item->capabilities[k]) == 0) {
                    return IVHS_FW3_INVALID_MANIFEST;
                }
            }
        }
    }
    return IVHS_FW3_OK;
}

static IvhsFw3Result visit(
    const IvhsFw3Descriptor *items,
    size_t count,
    size_t index,
    unsigned char *states,
    size_t *order,
    size_t *written
)
{
    size_t i;
    if (states[index] == 2u) return IVHS_FW3_OK;
    if (states[index] == 1u) return IVHS_FW3_DEPENDENCY_CYCLE;
    states[index] = 1u;
    for (i = 0u; i < items[index].dependency_count; ++i) {
        const size_t dependency = find_id(items, count, items[index].dependencies[i]);
        const IvhsFw3Result result = visit(items, count, dependency, states,
                                           order, written);
        if (result != IVHS_FW3_OK) return result;
    }
    states[index] = 2u;
    order[(*written)++] = index;
    return IVHS_FW3_OK;
}

IvhsFw3Result ivhs_fw3_resolve(
    const IvhsFw3Descriptor *items,
    size_t count,
    size_t *order,
    size_t capacity,
    size_t *written
)
{
    unsigned char states[IVHS_FW3_MAX_FRAMEWORKS] = {0u};
    size_t planned[IVHS_FW3_MAX_FRAMEWORKS];
    size_t planned_count = 0u;
    size_t i;
    IvhsFw3Result result;
    if (written == NULL) return IVHS_FW3_INVALID_ARGUMENT;
    *written = 0u;
    result = ivhs_fw3_validate(items, count);
    if (result != IVHS_FW3_OK) return result;
    for (i = 0u; i < count; ++i) {
        result = visit(items, count, i, states, planned, &planned_count);
        if (result != IVHS_FW3_OK) return result;
    }
    if (order == NULL || capacity < planned_count) return IVHS_FW3_BUFFER_TOO_SMALL;
    memcpy(order, planned, planned_count * sizeof(planned[0]));
    *written = planned_count;
    return IVHS_FW3_OK;
}

int ivhs_fw3_supports(const IvhsFw3Descriptor *item, const char *capability)
{
    size_t i;
    if (item == NULL || !valid_id(capability) ||
        (item->capability_count > 0u && item->capabilities == NULL)) return 0;
    for (i = 0u; i < item->capability_count; ++i) {
        if (item->capabilities[i] != NULL &&
            strcmp(item->capabilities[i], capability) == 0) return 1;
    }
    return 0;
}

void ivhs_fw3_health_record(IvhsFw3Health *health, int success,
                            uint64_t duration_ms, uint32_t diagnostic_code)
{
    if (health == NULL) return;
    if (health->invocations != UINT64_MAX) ++health->invocations;
    if (success) {
        if (health->successes != UINT64_MAX) ++health->successes;
        health->last_diagnostic = 0u;
    } else {
        if (health->failures != UINT64_MAX) ++health->failures;
        health->last_diagnostic = diagnostic_code;
    }
    health->last_duration_ms = duration_ms;
    if (duration_ms > health->max_duration_ms) {
        health->max_duration_ms = duration_ms;
    }
}

int ivhs_fw3_health_ready(const IvhsFw3Health *health)
{
    return health != NULL && health->invocations > 0u &&
           health->successes > 0u && health->failures == 0u;
}

const char *ivhs_fw3_result_name(IvhsFw3Result result)
{
    switch (result) {
    case IVHS_FW3_OK: return "ok";
    case IVHS_FW3_INVALID_ARGUMENT: return "invalid_argument";
    case IVHS_FW3_INVALID_MANIFEST: return "invalid_manifest";
    case IVHS_FW3_DUPLICATE_ID: return "duplicate_id";
    case IVHS_FW3_MISSING_DEPENDENCY: return "missing_dependency";
    case IVHS_FW3_DEPENDENCY_CYCLE: return "dependency_cycle";
    case IVHS_FW3_BUFFER_TOO_SMALL: return "buffer_too_small";
    default: return "unknown";
    }
}
