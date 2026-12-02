#include "reaper/intent.h"
#include <stdio.h>
#include <string.h>

static int fail(ReaperIntentError *error, ReaperIntentErrorCode code,
                size_t index, const char *message)
{
    if (error != NULL) {
        error->code = code;
        error->item_index = index;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return 0;
}
static void clear_error(ReaperIntentError *error)
{
    if (error != NULL) {
        error->code = REAPER_INTENT_ERROR_NONE;
        error->item_index = 0u;
        error->message[0] = '\0';
    }
}
static int value_valid(const ReaperIntentValue *value)
{
    if (value == NULL) return 0;
    switch (value->kind) {
    case REAPER_INTENT_VALUE_NULL:
    case REAPER_INTENT_VALUE_I64: return 1;
    case REAPER_INTENT_VALUE_BOOL:
        return value->as.boolean == 0 || value->as.boolean == 1;
    case REAPER_INTENT_VALUE_TEXT:
        return value->as.text.length <= REAPER_INTENT_MAX_TEXT_BYTES &&
            (value->as.text.length == 0u || value->as.text.data != NULL);
    default: return 0;
    }
}
static int name_valid(const char *name)
{
    size_t i;
    if (name == NULL || name[0] == '\0') return 0;
    for (i = 0u; name[i] != '\0'; ++i) {
        unsigned char ch = (unsigned char)name[i];
        if (i >= 95u) return 0;
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
              (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' ||
              ch == '.' || ch == '/')) return 0;
    }
    return 1;
}
static int record_valid(const ReaperIntentRecord *record)
{
    return record != NULL &&
        record->kind >= REAPER_INTENT_STREAM_STEM &&
        record->kind <= REAPER_INTENT_STREAM_INITIATIVE &&
        name_valid(record->key) && value_valid(&record->value);
}
static int nameset_valid(ReaperIntentNameSet set, int unique)
{
    size_t i, j;
    if (set.count > REAPER_INTENT_MAX_NAMES ||
        (set.count != 0u && set.items == NULL)) return 0;
    for (i = 0u; i < set.count; ++i) {
        if (!name_valid(set.items[i])) return 0;
        if (unique) for (j = 0u; j < i; ++j)
            if (strcmp(set.items[i], set.items[j]) == 0) return 0;
    }
    return 1;
}
static int nameset_contains(ReaperIntentNameSet set, const char *name)
{
    size_t i;
    for (i = 0u; i < set.count; ++i)
        if (strcmp(set.items[i], name) == 0) return 1;
    return 0;
}
static size_t nameset_missing_count(ReaperIntentNameSet required,
                                    ReaperIntentNameSet available)
{
    size_t i, count = 0u;
    for (i = 0u; i < required.count; ++i)
        if (!nameset_contains(available, required.items[i])) ++count;
    return count;
}
static void nameset_write_missing(ReaperIntentNameSet required,
                                  ReaperIntentNameSet available,
                                  ReaperIntentNameBuffer output)
{
    size_t i, written = 0u;
    for (i = 0u; i < required.count; ++i)
        if (!nameset_contains(available, required.items[i]))
            output.items[written++] = required.items[i];
}

int reaper_intent_get_at(const ReaperIntentValue *items, size_t count,
                         size_t index, ReaperIntentGetResult *result,
                         ReaperIntentError *error)
{
    clear_error(error);
    if (result == NULL || (count != 0u && items == NULL) ||
        count > REAPER_INTENT_MAX_RECORDS)
        return fail(error, REAPER_INTENT_ERROR_INVALID_ARGUMENT, index,
                    "invalid get input or result buffer");
    result->status = REAPER_INTENT_GET_MISSING;
    result->source_index = index;
    result->value.kind = REAPER_INTENT_VALUE_NULL;
    if (index >= count) return 1;
    if (!value_valid(&items[index])) {
        result->status = REAPER_INTENT_GET_INVALID;
        return fail(error, REAPER_INTENT_ERROR_INVALID_VALUE, index,
                    "selected value is malformed");
    }
    result->value = items[index];
    result->status = items[index].kind == REAPER_INTENT_VALUE_NULL
        ? REAPER_INTENT_GET_EXPLICIT_NULL : REAPER_INTENT_GET_FOUND;
    return 1;
}

int reaper_intent_select_kind(ReaperIntentStreamKind kind,
                              const ReaperIntentRecord *records,
                              size_t record_count, ReaperIntentRecord *output,
                              size_t output_capacity, size_t *output_count,
                              ReaperIntentError *error)
{
    size_t i, selected = 0u;
    clear_error(error);
    if (output_count == NULL || (record_count != 0u && records == NULL) ||
        record_count > REAPER_INTENT_MAX_RECORDS ||
        kind < REAPER_INTENT_STREAM_STEM ||
        kind > REAPER_INTENT_STREAM_INITIATIVE)
        return fail(error, REAPER_INTENT_ERROR_INVALID_ARGUMENT, 0u,
                    "invalid stream selection arguments");
    *output_count = 0u;
    for (i = 0u; i < record_count; ++i) {
        if (!record_valid(&records[i]))
            return fail(error, REAPER_INTENT_ERROR_INVALID_RECORD, i,
                        "stream record is malformed");
        if (records[i].kind == kind) ++selected;
    }
    if (selected > output_capacity || (selected != 0u && output == NULL))
        return fail(error, REAPER_INTENT_ERROR_BUFFER_TOO_SMALL, selected,
                    "selection output capacity is too small");
    selected = 0u;
    for (i = 0u; i < record_count; ++i)
        if (records[i].kind == kind) output[selected++] = records[i];
    *output_count = selected;
    return 1;
}

#define DEFINE_CHANNEL_WRAPPER(function_name, channel_kind) \
int function_name(const ReaperIntentRecord *records, size_t record_count, \
                  ReaperIntentRecord *output, size_t output_capacity, \
                  size_t *output_count, ReaperIntentError *error) \
{ \
    return reaper_intent_select_kind(channel_kind, records, record_count, \
        output, output_capacity, output_count, error); \
}
DEFINE_CHANNEL_WRAPPER(reaper_intent_get_stem, REAPER_INTENT_STREAM_STEM)
DEFINE_CHANNEL_WRAPPER(reaper_intent_get_steam, REAPER_INTENT_STREAM_STEAM)
DEFINE_CHANNEL_WRAPPER(reaper_intent_get_stream, REAPER_INTENT_STREAM_STREAM)
DEFINE_CHANNEL_WRAPPER(reaper_intent_get_initiative, REAPER_INTENT_STREAM_INITIATIVE)

int reaper_intent_decart_l(const ReaperIntentDimension *dimensions,
                           size_t dimension_count, size_t maximum_combinations,
                           ReaperIntentValue *output, size_t output_capacity,
                           ReaperIntentDecartResult *result,
                           ReaperIntentError *error)
{
    size_t product = 1u, required_cells, i, row;
    clear_error(error);
    if (result == NULL || (dimension_count != 0u && dimensions == NULL))
        return fail(error, REAPER_INTENT_ERROR_INVALID_ARGUMENT, 0u,
                    "invalid Cartesian expansion arguments");
    result->tuple_count = 0u;
    result->dimension_count = dimension_count;
    if (dimension_count > REAPER_INTENT_MAX_DIMENSIONS ||
        maximum_combinations == 0u ||
        maximum_combinations > REAPER_INTENT_MAX_COMBINATIONS)
        return fail(error, REAPER_INTENT_ERROR_LIMIT, dimension_count,
                    "Cartesian limit is outside the supported bound");

    for (i = 0u; i < dimension_count; ++i) {
        size_t j, count = dimensions[i].count;
        if (count != 0u && dimensions[i].items == NULL)
            return fail(error, REAPER_INTENT_ERROR_INVALID_ARGUMENT, i,
                        "non-empty dimension has no item storage");
        if (count > REAPER_INTENT_MAX_RECORDS)
            return fail(error, REAPER_INTENT_ERROR_LIMIT, i,
                        "dimension count exceeds the framework bound");
        for (j = 0u; j < count; ++j)
            if (!value_valid(&dimensions[i].items[j]))
                return fail(error, REAPER_INTENT_ERROR_INVALID_VALUE, j,
                            "Cartesian dimension contains an invalid value");
        if (count == 0u) product = 0u;
        else if (product != 0u) {
            if (count > maximum_combinations ||
                product > maximum_combinations / count)
                return fail(error, REAPER_INTENT_ERROR_LIMIT, i,
                            "Cartesian product exceeds maximum combination count");
            product *= count;
        }
    }
    if (product > maximum_combinations)
        return fail(error, REAPER_INTENT_ERROR_LIMIT, dimension_count,
                    "Cartesian product exceeds maximum combination count");
    if (dimension_count != 0u && product > SIZE_MAX / dimension_count)
        return fail(error, REAPER_INTENT_ERROR_LIMIT, dimension_count,
                    "Cartesian output size overflows size_t");
    required_cells = product * dimension_count;
    if (required_cells > output_capacity ||
        (required_cells != 0u && output == NULL))
        return fail(error, REAPER_INTENT_ERROR_BUFFER_TOO_SMALL, required_cells,
                    "Cartesian output buffer is too small");

    for (row = 0u; row < product && dimension_count != 0u; ++row) {
        size_t remainder = row, dimension = dimension_count;
        while (dimension > 0u) {
            size_t item_count, item_index;
            --dimension;
            item_count = dimensions[dimension].count;
            item_index = remainder % item_count;
            remainder /= item_count;
            output[row * dimension_count + dimension] =
                dimensions[dimension].items[item_index];
        }
    }
    result->tuple_count = product;
    return 1;
}

int reaper_intent_complete_all(ReaperIntentNameSet required_operations,
                               ReaperIntentNameSet available_operations,
                               ReaperIntentNameSet required_includes,
                               ReaperIntentNameSet available_includes,
                               ReaperIntentNameBuffer missing_operations,
                               ReaperIntentNameBuffer missing_includes,
                               ReaperIntentCompleteness *result,
                               ReaperIntentError *error)
{
    size_t missing_ops, missing_incs;
    clear_error(error);
    if (result == NULL ||
        !nameset_valid(required_operations, 1) ||
        !nameset_valid(available_operations, 0) ||
        !nameset_valid(required_includes, 1) ||
        !nameset_valid(available_includes, 0))
        return fail(error, REAPER_INTENT_ERROR_INVALID_NAME, 0u,
                    "required and available name sets must be valid");
    missing_ops = nameset_missing_count(required_operations, available_operations);
    missing_incs = nameset_missing_count(required_includes, available_includes);
    if (missing_ops > missing_operations.capacity ||
        (missing_ops != 0u && missing_operations.items == NULL) ||
        missing_incs > missing_includes.capacity ||
        (missing_incs != 0u && missing_includes.items == NULL))
        return fail(error, REAPER_INTENT_ERROR_BUFFER_TOO_SMALL, 0u,
                    "completeness report buffer is too small");
    if (missing_ops != 0u)
        nameset_write_missing(required_operations, available_operations, missing_operations);
    if (missing_incs != 0u)
        nameset_write_missing(required_includes, available_includes, missing_includes);
    result->missing_operation_count = missing_ops;
    result->missing_include_count = missing_incs;
    result->complete = missing_ops == 0u && missing_incs == 0u;
    return 1;
}

static int value_equal(const ReaperIntentValue *left, const ReaperIntentValue *right)
{
    if (!value_valid(left) || !value_valid(right) || left->kind != right->kind)
        return 0;
    switch (left->kind) {
    case REAPER_INTENT_VALUE_NULL: return 1;
    case REAPER_INTENT_VALUE_BOOL: return left->as.boolean == right->as.boolean;
    case REAPER_INTENT_VALUE_I64: return left->as.i64 == right->as.i64;
    case REAPER_INTENT_VALUE_TEXT:
        return left->as.text.length == right->as.text.length &&
            (left->as.text.length == 0u ||
             memcmp(left->as.text.data, right->as.text.data,
                    left->as.text.length) == 0);
    default: return 0;
    }
}

int reaper_intent_method_example(const ReaperIntentValue *expected,
                                 const ReaperIntentValue *observed,
                                 int *matches, ReaperIntentError *error)
{
    clear_error(error);
    if (expected == NULL || observed == NULL || matches == NULL ||
        !value_valid(expected) || !value_valid(observed))
        return fail(error, REAPER_INTENT_ERROR_INVALID_VALUE, 0u,
                    "method example requires two valid values");
    *matches = value_equal(expected, observed);
    return 1;
}

int reaper_intent_function_sanctuary(uint32_t declared_effects,
                                     int *is_sanctuary, ReaperIntentError *error)
{
    clear_error(error);
    if (is_sanctuary == NULL)
        return fail(error, REAPER_INTENT_ERROR_INVALID_ARGUMENT, 0u,
                    "sanctuary result pointer is required");
    if ((declared_effects & ~REAPER_INTENT_EFFECT_ALL) != 0u)
        return fail(error, REAPER_INTENT_ERROR_UNKNOWN_EFFECT, 0u,
                    "function declares an unknown effect bit");
    *is_sanctuary = declared_effects == 0u;
    return 1;
}

int reaper_intent_framework_create(size_t maximum_combinations,
                                   ReaperIntentFramework *framework,
                                   ReaperIntentError *error)
{
    clear_error(error);
    if (framework == NULL)
        return fail(error, REAPER_INTENT_ERROR_INVALID_ARGUMENT, 0u,
                    "framework output pointer is required");
    if (maximum_combinations == 0u ||
        maximum_combinations > REAPER_INTENT_MAX_COMBINATIONS)
        return fail(error, REAPER_INTENT_ERROR_LIMIT, 0u,
                    "framework combination budget is outside the supported range");
    framework->abi_version = REAPER_INTENT_ABI_VERSION;
    framework->maximum_dimensions = REAPER_INTENT_MAX_DIMENSIONS;
    framework->maximum_combinations = maximum_combinations;
    framework->permitted_effects = 0u;
    framework->null_policy = REAPER_INTENT_NULL_EXPLICIT;
    framework->deterministic_order = 1;
    framework->transactional_output = 1;
    return 1;
}
