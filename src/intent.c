#include "reaper/intent.h"

#include <stdio.h>
#include <string.h>

static int fail(ReaperIntentError *error, ReaperIntentErrorCode code,
                size_t item_index, const char *message)
{
    if (error != NULL) {
        error->code = code;
        error->item_index = item_index;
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
    case REAPER_INTENT_VALUE_I64:
        return 1;
    case REAPER_INTENT_VALUE_BOOL:
        return value->as.boolean == 0 || value->as.boolean == 1;
    case REAPER_INTENT_VALUE_TEXT:
        return (value->as.text.length == 0u ||
                value->as.text.data != NULL) &&
               value->as.text.length <= REAPER_INTENT_MAX_TEXT_BYTES;
    default:
        return 0;
    }
}

static int name_valid(const char *name)
{
    size_t index;
    if (name == NULL || name[0] == '\0') return 0;
    for (index = 0u; name[index] != '\0'; ++index) {
        const unsigned char ch = (unsigned char)name[index];
        if (index >= 95u) return 0;
        if (!((ch >= (unsigned char)'a' && ch <= (unsigned char)'z') ||
              (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z') ||
              (ch >= (unsigned char)'0' && ch <= (unsigned char)'9') ||
              ch == (unsigned char)'_' || ch == (unsigned char)'-' ||
              ch == (unsigned char)'.' || ch == (unsigned char)'/')) {
            return 0;
        }
    }
    return 1;
}

static int record_valid(const ReaperIntentRecord *record)
{
    return record != NULL &&
           record->kind >= REAPER_INTENT_STREAM_STEM &&
           record->kind <= REAPER_INTENT_STREAM_INITIATIVE &&
           name_valid(record->key) &&
           value_valid(&record->value);
}

static int nameset_valid(ReaperIntentNameSet set, int require_unique)
{
    size_t index;
    size_t previous;
    if (set.count > REAPER_INTENT_MAX_NAMES ||
        (set.count != 0u && set.items == NULL)) return 0;
    for (index = 0u; index < set.count; ++index) {
        if (!name_valid(set.items[index])) return 0;
        if (require_unique) {
            for (previous = 0u; previous < index; ++previous) {
                if (strcmp(set.items[index], set.items[previous]) == 0) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

static int nameset_contains(ReaperIntentNameSet set, const char *name)
{
    size_t index;
    for (index = 0u; index < set.count; ++index) {
        if (strcmp(set.items[index], name) == 0) return 1;
    }
    return 0;
}

static size_t nameset_missing_count(ReaperIntentNameSet required,
                                    ReaperIntentNameSet available)
{
    size_t index;
    size_t missing = 0u;
    for (index = 0u; index < required.count; ++index) {
        if (!nameset_contains(available, required.items[index])) ++missing;
    }
    return missing;
}

static void nameset_write_missing(ReaperIntentNameSet required,
                                  ReaperIntentNameSet available,
                                  ReaperIntentNameBuffer output)
{
    size_t index;
    size_t written = 0u;
    for (index = 0u; index < required.count; ++index) {
        if (!nameset_contains(available, required.items[index])) {
            output.items[written++] = required.items[index];
        }
    }
}

int reaper_intent_get_at(const ReaperIntentValue *items, size_t count,
                         size_t index, ReaperIntentGetResult *result,
                         ReaperIntentError *error)
{
    clear_error(error);
    if (result == NULL || (count != 0u && items == NULL) ||
        count > REAPER_INTENT_MAX_RECORDS) {
        return fail(error, REAPER_INTENT_ERROR_INVALID_ARGUMENT, index,
                    "invalid get input or result buffer");
    }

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
        ? REAPER_INTENT_GET_EXPLICIT_NULL
        : REAPER_INTENT_GET_FOUND;
    return 1;
}

int reaper_intent_select_kind(ReaperIntentStreamKind kind,
                              const ReaperIntentRecord *records,
                              size_t record_count,
                              ReaperIntentRecord *output,
                              size_t output_capacity,
                              size_t *output_count,
                              ReaperIntentError *error)
{
    size_t index;
    size_t selected = 0u;
    clear_error(error);
    if (output_count == NULL ||
        (record_count != 0u && records == NULL) ||
        record_count > REAPER_INTENT_MAX_RECORDS ||
        kind < REAPER_INTENT_STREAM_STEM ||
        kind > REAPER_INTENT_STREAM_INITIATIVE) {
        return fail(error, REAPER_INTENT_ERROR_INVALID_ARGUMENT, 0u,
                    "invalid stream selection arguments");
    }
    *output_count = 0u;

    for (index = 0u; index < record_count; ++index) {
        if (!record_valid(&records[index])) {
            return fail(error, REAPER_INTENT_ERROR_INVALID_RECORD, index,
                        "stream record is malformed");
        }
        if (records[index].kind == kind) ++selected;
    }

    if (selected > output_capacity ||
        (selected != 0u && output == NULL)) {
        return fail(error, REAPER_INTENT_ERROR_BUFFER_TOO_SMALL, selected,
                    "selection output capacity is too small");
    }

    selected = 0u;
    for (index = 0u; index < record_count; ++index) {
        if (records[index].kind == kind) {
            output[selected++] = records[index];
        }
    }
    *output_count = selected;
    return 1;
}

int reaper_intent_get_stem(const ReaperIntentRecord *records,
                           size_t record_count, ReaperIntentRecord *output,
                           size_t output_capacity, size_t *output_count,
                           ReaperIntentError *error)
{
    return reaper_intent_select_kind(REAPER_INTENT_STREAM_STEM, records,
        record_count, output, output_capacity, output_count, error);
}

int reaper_intent_get_steam(const ReaperIntentRecord *records,
                            size_t record_count, ReaperIntentRecord *output,
                            size_t output_capacity, size_t *output_count,
                            ReaperIntentError *error)
{
    return reaper_intent_select_kind(REAPER_INTENT_STREAM_STEAM, records,
        record_count, output, output_capacity, output_count, error);
}

int reaper_intent_get_stream(const ReaperIntentRecord *records,
                             size_t record_count, ReaperIntentRecord *output,
                             size_t output_capacity, size_t *output_count,
                             ReaperIntentError *error)
{
    return reaper_intent_select_kind(REAPER_INTENT_STREAM_STREAM, records,
        record_count, output, output_capacity, output_count, error);
}

int reaper_intent_get_initiative(const ReaperIntentRecord *records,
                                 size_t record_count,
                                 ReaperIntentRecord *output,
                                 size_t output_capacity,
                                 size_t *output_count,
                                 ReaperIntentError *error)
{
    return reaper_intent_select_kind(REAPER_INTENT_STREAM_INITIATIVE, records,
        record_count, output, output_capacity, output_count, error);
}

int reaper_intent_decart_l(const ReaperIntentDimension *dimensions,
                           size_t dimension_count,
                           size_t maximum_combinations,
                           ReaperIntentValue *output,
                           size_t output_capacity,
                           ReaperIntentDecartResult *result,
                           ReaperIntentError *error)
{
    size_t product = 1u;
    size_t required_cells;
    size_t index;
    size_t row;

    clear_error(error);
    if (result == NULL ||
        (dimension_count != 0u && dimensions == NULL)) {
        return fail(error, REAPER_INTENT_ERROR_INVALID_ARGUMENT, 0u,
                    "invalid Cartesian expansion arguments");
    }
    result->tuple_count = 0u;
    result->dimension_count = dimension_count;

    if (dimension_count > REAPER_INTENT_MAX_DIMENSIONS ||
        maximum_combinations == 0u ||
        maximum_combinations > REAPER_INTENT_MAX_COMBINATIONS) {
        return fail(error, REAPER_INTENT_ERROR_LIMIT, dimension_count,
                    "Cartesian expansion limit is outside the framework bound");
    }

    for (index = 0u; index < dimension_count; ++index) {
        size_t item_index;
        if (dimensions[index].count != 0u &&
            dimensions[index].items == NULL) {
            return fail(error, REAPER_INTENT_ERROR_INVALID_ARGUMENT, index,
                        "non-empty dimension has no item storage");
        }
        if (dimensions[index].count > REAPER_INTENT_MAX_RECORDS) {
            return fail(error, REAPER_INTENT_ERROR_LIMIT, index,
                        "dimension item count exceeds the framework bound");
        }
        for (item_index = 0u; item_index < dimensions[index].count;
             ++item_index) {
            if (!value_valid(&dimensions[index].items[item_index])) {
                return fail(error, REAPER_INTENT_ERROR_INVALID_VALUE,
                            item_index, "Cartesian dimension contains an invalid value");
            }
        }
        if (dimensions[index].count == 0u) {
            product = 0u;
        } else if (product != 0u) {
            if (product > maximum_combinations / dimensions[index].count) {
                return fail(error, REAPER_INTENT_ERROR_LIMIT, index,
                            "Cartesian product exceeds maximum combination count");
            }
            product *= dimensions[index].count;
        }
    }

    if (product > maximum_combinations) {
        return fail(error, REAPER_INTENT_ERROR_LIMIT, dimension_count,
                    "Cartesian product exceeds maximum combination count");
    }
    if (dimension_count != 0u &&
        product > SIZE_MAX / dimension_count) {
        return fail(error, REAPER_INTENT_ERROR_LIMIT, dimension_count,
                    "Cartesian output size overflows size_t");
    }
    required_cells = product * dimension_count;
    if (required_cells > output_capacity ||
        (required_cells != 0u && output == NULL)) {
        return fail(error, REAPER_INTENT_ERROR_BUFFER_TOO_SMALL,
                    required_cells,
                    "Cartesian output buffer is too small");
    }

    if (product != 0u && dimension_count != 0u) {
        for (row = 0u; row < product; ++row) {
            size_t remainder = row;
            size_t dimension_index = dimension_count;
            while (dimension_index > 0u) {
                size_t item_index;
                size_t item_count;
                --dimension_index;
                item_count = dimensions[dimension_index].count;
                item_index = remainder % item_count;
                remainder /= item_count;
                output[row * dimension_count + dimension_index] =
                    dimensions[dimension_index].items[item_index];
            }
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
    size_t missing_operation_count;
    size_t missing_include_count;
    clear_error(error);
    if (result == NULL ||
        !nameset_valid(required_operations, 1) ||
        !nameset_valid(available_operations, 0) ||
        !nameset_valid(required_includes, 1) ||
        !nameset_valid(available_includes, 0)) {
        return fail(error, REAPER_INTENT_ERROR_INVALID_NAME, 0u,
                    "required and available name sets must be valid");
    }

    missing_operation_count =
        nameset_missing_count(required_operations, available_operations);
    missing_include_count =
        nameset_missing_count(required_includes, available_includes);

    if (missing_operation_count > missing_operations.capacity ||
        (missing_operation_count != 0u && missing_operations.items == NULL) ||
        missing_include_count > missing_includes.capacity ||
        (missing_include_count != 0u && missing_includes.items == NULL)) {
        return fail(error, REAPER_INTENT_ERROR_BUFFER_TOO_SMALL, 0u,
                    "completeness report buffer is too small");
    }

    if (missing_operation_count != 0u) {
        nameset_write_missing(required_operations, available_operations,
                              missing_operations);
    }
    if (missing_include_count != 0u) {
        nameset_write_missing(required_includes, available_includes,
                              missing_includes);
    }

    result->missing_operation_count = missing_operation_count;
    result->missing_include_count = missing_include_count;
    result->complete =
        missing_operation_count == 0u && missing_include_count == 0u;
    return 1;
}

static int value_equal(const ReaperIntentValue *left,
                       const ReaperIntentValue *right)
{
    if (!value_valid(left) || !value_valid(right) ||
        left->kind != right->kind) return 0;
    switch (left->kind) {
    case REAPER_INTENT_VALUE_NULL:
        return 1;
    case REAPER_INTENT_VALUE_BOOL:
        return left->as.boolean == right->as.boolean;
    case REAPER_INTENT_VALUE_I64:
        return left->as.i64 == right->as.i64;
    case REAPER_INTENT_VALUE_TEXT:
        return left->as.text.length == right->as.text.length &&
            (left->as.text.length == 0u ||
             memcmp(left->as.text.data, right->as.text.data,
                    left->as.text.length) == 0);
    default:
        return 0;
    }
}

int reaper_intent_method_example(const ReaperIntentValue *expected,
                                 const ReaperIntentValue *observed,
                                 int *matches, ReaperIntentError *error)
{
    clear_error(error);
    if (expected == NULL || observed == NULL || matches == NULL ||
        !value_valid(expected) || !value_valid(observed)) {
        return fail(error, REAPER_INTENT_ERROR_INVALID_VALUE, 0u,
                    "method example requires two valid values");
    }
    *matches = value_equal(expected, observed);
    return 1;
}

int reaper_intent_function_sanctuary(uint32_t declared_effects,
                                    int *is_sanctuary,
                                    ReaperIntentError *error)
{
    clear_error(error);
    if (is_sanctuary == NULL) {
        return fail(error, REAPER_INTENT_ERROR_INVALID_ARGUMENT, 0u,
                    "sanctuary result pointer is required");
    }
    if ((declared_effects & ~REAPER_INTENT_EFFECT_ALL) != 0u) {
        return fail(error, REAPER_INTENT_ERROR_UNKNOWN_EFFECT, 0u,
                    "function declares an unknown effect bit");
    }
    *is_sanctuary = declared_effects == 0u;
    return 1;
}

int reaper_intent_framework_create(size_t maximum_combinations,
                                  ReaperIntentFramework *framework,
                                  ReaperIntentError *error)
{
    clear_error(error);
    if (framework == NULL) {
        return fail(error, REAPER_INTENT_ERROR_INVALID_ARGUMENT, 0u,
                    "framework output pointer is required");
    }
    if (maximum_combinations == 0u ||
        maximum_combinations > REAPER_INTENT_MAX_COMBINATIONS) {
        return fail(error, REAPER_INTENT_ERROR_LIMIT, 0u,
                    "framework combination budget is outside the supported range");
    }

    framework->abi_version = REAPER_INTENT_ABI_VERSION;
    framework->maximum_dimensions = REAPER_INTENT_MAX_DIMENSIONS;
    framework->maximum_combinations = maximum_combinations;
    framework->permitted_effects = 0u;
    framework->null_policy = REAPER_INTENT_NULL_EXPLICIT;
    framework->deterministic_order = 1;
    framework->transactional_output = 1;
    return 1;
}
