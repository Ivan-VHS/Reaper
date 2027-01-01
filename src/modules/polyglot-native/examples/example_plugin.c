#include "ivhs_polyglot.h"
#include <limits.h>

static ivhs_status ivhs_example_multiply(
    void *module_state, const ivhs_value *arguments, size_t argument_count,
    ivhs_value *result, ivhs_error *error)
{
    (void)module_state;
    (void)error;
    if (argument_count != 2u || arguments[0].kind != IVHS_VALUE_I64 ||
        arguments[1].kind != IVHS_VALUE_I64) return IVHS_STATUS_INVALID_ARGUMENT;

    {
        const int64_t left = arguments[0].as.i64;
        const int64_t right = arguments[1].as.i64;
        if ((left > 0 && right > 0 && left > INT64_MAX / right) ||
            (left > 0 && right < 0 && right < INT64_MIN / left) ||
            (left < 0 && right > 0 && left < INT64_MIN / right) ||
            (left < 0 && right < 0 && left < INT64_MAX / right))
            return IVHS_STATUS_MODULE_FAILURE;
        result->kind = IVHS_VALUE_I64;
        result->flags = 0u;
        result->as.i64 = left * right;
    }
    return IVHS_STATUS_OK;
}

static const ivhs_function ivhs_example_functions[] = {
    { "multiply", 2u, 2u, ivhs_example_multiply }
};
static const ivhs_module ivhs_example_module = {
    IVHS_POLYGLOT_MODULE_MAGIC, IVHS_POLYGLOT_ABI_VERSION,
    (uint32_t)sizeof(ivhs_module), 0u, "ivhs.example.math", NULL,
    sizeof(ivhs_example_functions) / sizeof(ivhs_example_functions[0]),
    ivhs_example_functions, NULL
};

IVHS_PLUGIN_EXPORT const ivhs_module *ivhs_polyglot_plugin_v1(void)
{
    return &ivhs_example_module;
}
