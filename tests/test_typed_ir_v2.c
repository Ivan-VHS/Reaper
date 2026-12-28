#include "reaper/typed_ir_v2.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static const unsigned char source_text[] = "42";
static const ReaperSourceFile sources[] = {
    { 7u, "examples/effect.rpr", source_text, sizeof source_text - 1u, 1u }
};
static const ReaperSpan spans[] = {
    { 3u, 7u, 0u, sizeof source_text - 1u, 1u, 1u, 1u, 3u }
};
static const ReaperTypedIrType types[] = {
    { 0u, REAPER_TIR_TYPE_UNIT, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
      0u, 0u, 1u, 0u, 0u, 3u, "unit" },
    { 1u, REAPER_TIR_TYPE_I64, REAPER_TIR_TYPE_FLAG_NONE, REAPER_TIR_NO_ID,
      0u, 8u, 8u, 0u, 0u, 3u, "i64" }
};
static const ReaperTypedIrValue values[] = {
    { 0u, 10u, 1u, REAPER_TIR_OP_CONST_I64,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 42, 3u }
};
static const ReaperTypedIrBlock blocks[] = {
    { 10u, 9u, 0u, 1u, REAPER_TIR_TERM_RETURN, 0u,
      REAPER_TIR_NO_ID, REAPER_TIR_NO_ID, 3u }
};
static const ReaperTypedIrFunction functions[] = {
    { 9u, "main", 1u, 0u, 0u, 0u, 1u, 10u, 3u }
};
static const ReaperTypedIrModule base = {
    REAPER_TIR_VERSION, "x86_64-unknown-linux-gnu", 8u, 8u,
    { sources, 1u, spans, 1u },
    types, sizeof types / sizeof types[0],
    NULL, 0u, NULL, 0u,
    values, sizeof values / sizeof values[0],
    blocks, sizeof blocks / sizeof blocks[0],
    functions, sizeof functions / sizeof functions[0]
};

static ReaperTypedIrV2ValueContract value_contracts[] = {
    { 0u, REAPER_TIR_V2_OWNERSHIP_TRIVIAL, REAPER_TIR_V2_NO_REGION, 0u, 0u }
};
static ReaperTypedIrV2FunctionContract function_contracts[] = {
    { 9u, 0u, 0u, REAPER_TIR_V2_FUNCTION_PURE }
};
static ReaperTypedIrV2Module module = {
    REAPER_TIR_V2_VERSION, &base, 0u, 0u,
    value_contracts, sizeof value_contracts / sizeof value_contracts[0],
    function_contracts, sizeof function_contracts / sizeof function_contracts[0]
};

static void valid_pure_module_is_accepted(void) {
    ReaperTypedIrV2Error error;
    assert(reaper_typed_ir_v2_verify(&module, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_NONE);
    assert(strcmp(reaper_typed_ir_v2_error_name(error.code), "none") == 0);
    assert(strcmp(reaper_typed_ir_v2_ownership_name(
        REAPER_TIR_V2_OWNERSHIP_TRIVIAL), "trivial") == 0);
}

static void effects_require_module_policy_and_capabilities(void) {
    ReaperTypedIrV2Error error;
    function_contracts[0].flags = 0u;
    function_contracts[0].declared_effects = REAPER_TIR_V2_EFFECT_FS_READ;
    function_contracts[0].required_capabilities = REAPER_TIR_V2_CAP_FS_READ;
    module.permitted_effects = REAPER_TIR_V2_EFFECT_FS_READ;
    module.granted_capabilities = REAPER_TIR_V2_CAP_FS_READ;
    assert(reaper_typed_ir_v2_verify(&module, &error));

    module.granted_capabilities = 0u;
    assert(!reaper_typed_ir_v2_verify(&module, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_CAPABILITY);

    module.granted_capabilities = REAPER_TIR_V2_CAP_FS_READ;
    module.permitted_effects = 0u;
    assert(!reaper_typed_ir_v2_verify(&module, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_EFFECT);

    module.permitted_effects = REAPER_TIR_V2_EFFECT_FS_READ;
    function_contracts[0].required_capabilities = 0u;
    assert(!reaper_typed_ir_v2_verify(&module, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_CAPABILITY);

    module.permitted_effects = 0u;
    module.granted_capabilities = 0u;
    function_contracts[0].declared_effects = 0u;
    function_contracts[0].required_capabilities = 0u;
    value_contracts[0].observed_effects = 0u;
    value_contracts[0].required_capabilities = 0u;
    function_contracts[0].flags = REAPER_TIR_V2_FUNCTION_PURE;
}

static void language_profile_flags_are_checked(void) {
    ReaperTypedIrV2Error error;

    function_contracts[0].flags = REAPER_TIR_V2_FUNCTION_ASYNC;
    function_contracts[0].declared_effects = REAPER_TIR_V2_EFFECT_TASK;
    function_contracts[0].required_capabilities = REAPER_TIR_V2_CAP_SCHEDULER;
    module.permitted_effects = REAPER_TIR_V2_EFFECT_TASK;
    module.granted_capabilities = REAPER_TIR_V2_CAP_SCHEDULER;
    assert(reaper_typed_ir_v2_verify(&module, &error));

    function_contracts[0].flags = REAPER_TIR_V2_FUNCTION_FFI;
    function_contracts[0].declared_effects = REAPER_TIR_V2_EFFECT_FFI;
    function_contracts[0].required_capabilities = REAPER_TIR_V2_CAP_FFI;
    module.permitted_effects = REAPER_TIR_V2_EFFECT_FFI;
    module.granted_capabilities = REAPER_TIR_V2_CAP_FFI;
    assert(reaper_typed_ir_v2_verify(&module, &error));

    function_contracts[0].flags = REAPER_TIR_V2_FUNCTION_ACTOR;
    function_contracts[0].declared_effects = REAPER_TIR_V2_EFFECT_MESSAGE;
    function_contracts[0].required_capabilities = REAPER_TIR_V2_CAP_MESSAGE;
    module.permitted_effects = REAPER_TIR_V2_EFFECT_MESSAGE;
    module.granted_capabilities = REAPER_TIR_V2_CAP_MESSAGE;
    assert(reaper_typed_ir_v2_verify(&module, &error));

    function_contracts[0].flags = REAPER_TIR_V2_FUNCTION_UNSAFE;
    function_contracts[0].declared_effects = REAPER_TIR_V2_EFFECT_UNSAFE;
    function_contracts[0].required_capabilities = REAPER_TIR_V2_CAP_UNSAFE;
    module.permitted_effects = REAPER_TIR_V2_EFFECT_UNSAFE;
    module.granted_capabilities = REAPER_TIR_V2_CAP_UNSAFE;
    assert(reaper_typed_ir_v2_verify(&module, &error));

    function_contracts[0].flags = REAPER_TIR_V2_FUNCTION_NO_PANIC;
    function_contracts[0].declared_effects = REAPER_TIR_V2_EFFECT_PANIC;
    function_contracts[0].required_capabilities = REAPER_TIR_V2_CAP_PANIC;
    module.permitted_effects = REAPER_TIR_V2_EFFECT_PANIC;
    module.granted_capabilities = REAPER_TIR_V2_CAP_PANIC;
    assert(!reaper_typed_ir_v2_verify(&module, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_EFFECT);

    function_contracts[0].flags = REAPER_TIR_V2_FUNCTION_REALTIME;
    function_contracts[0].declared_effects = REAPER_TIR_V2_EFFECT_BLOCKING;
    function_contracts[0].required_capabilities = REAPER_TIR_V2_CAP_BLOCKING;
    module.permitted_effects = REAPER_TIR_V2_EFFECT_BLOCKING;
    module.granted_capabilities = REAPER_TIR_V2_CAP_BLOCKING;
    assert(!reaper_typed_ir_v2_verify(&module, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_EFFECT);

    function_contracts[0].flags = REAPER_TIR_V2_FUNCTION_PURE;
    function_contracts[0].declared_effects = 0u;
    function_contracts[0].required_capabilities = 0u;
    module.permitted_effects = 0u;
    module.granted_capabilities = 0u;
}

static void invalid_regions_ownership_and_masks_are_rejected(void) {
    ReaperTypedIrV2Error error;
    value_contracts[0].ownership = REAPER_TIR_V2_OWNERSHIP_SHARED_BORROW;
    value_contracts[0].region_id = 1u;
    assert(!reaper_typed_ir_v2_verify(&module, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_OWNERSHIP);

    value_contracts[0].ownership = REAPER_TIR_V2_OWNERSHIP_TRIVIAL;
    value_contracts[0].region_id = 1u;
    assert(!reaper_typed_ir_v2_verify(&module, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_OWNERSHIP);

    value_contracts[0].region_id = REAPER_TIR_V2_NO_REGION;
    module.granted_capabilities = UINT64_C(1) << 63;
    assert(!reaper_typed_ir_v2_verify(&module, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_MODULE_POLICY);

    module.granted_capabilities = 0u;
    module.version = 99u;
    assert(!reaper_typed_ir_v2_verify(&module, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_VERSION);
    module.version = REAPER_TIR_V2_VERSION;
}

static void malformed_module_arrays_fail_closed(void) {
    ReaperTypedIrV2Error error;
    ReaperTypedIrV2Module broken = module;

    assert(!reaper_typed_ir_v2_verify(NULL, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_BASE_IR);

    broken.base = NULL;
    assert(!reaper_typed_ir_v2_verify(&broken, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_BASE_IR);

    broken = module;
    broken.functions = NULL;
    assert(!reaper_typed_ir_v2_verify(&broken, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_FUNCTION_CONTRACT);

    broken = module;
    broken.values = NULL;
    assert(!reaper_typed_ir_v2_verify(&broken, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_VALUE_CONTRACT);

    broken = module;
    broken.function_count = 0u;
    assert(!reaper_typed_ir_v2_verify(&broken, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_FUNCTION_CONTRACT);

    broken = module;
    broken.value_count = 0u;
    assert(!reaper_typed_ir_v2_verify(&broken, &error));
    assert(error.code == REAPER_TIR_V2_ERROR_VALUE_CONTRACT);
}

int main(void) {
    valid_pure_module_is_accepted();
    effects_require_module_policy_and_capabilities();
    language_profile_flags_are_checked();
    invalid_regions_ownership_and_masks_are_rejected();
    malformed_module_arrays_fail_closed();
    puts("Typed IR v2 contract tests: 5 groups passed");
    return 0;
}
