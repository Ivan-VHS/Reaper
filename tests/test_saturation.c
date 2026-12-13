#include "reaper/saturation.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static ReaperTypedEntry typed_entries[8];
static size_t typed_buckets[16];
static char typed_strings[1024];
static ReaperTypedArgumentSpec typed_arguments[16];
static ReaperTypedRegistry typed_registry;
static ReaperSaturationExport export_storage[4];
static ReaperSaturationRegistry saturation;
static size_t handler_calls;

static ReaperTypedValue number(int64_t value) {
    ReaperTypedValue result;
    memset(&result, 0, sizeof(result));
    result.kind = REAPER_TYPED_I64;
    result.as.i64 = value;
    return result;
}

static ReaperTypedStatus add_values(void *context, const ReaperTypedValue *arguments,
                                    size_t count, ReaperTypedValue *result) {
    (void)context;
    ++handler_calls;
    if (count == 0U || result == NULL) return REAPER_TYPED_HANDLER_ERROR;
    result->kind = REAPER_TYPED_I64;
    result->as.i64 = arguments[0].as.i64;
    if (count > 1U) result->as.i64 += arguments[1].as.i64;
    return REAPER_TYPED_OK;
}

static ReaperTypedStatus no_op(void *context, const ReaperTypedValue *arguments,
                               size_t count, ReaperTypedValue *result) {
    (void)context;
    (void)arguments;
    (void)count;
    (void)result;
    ++handler_calls;
    return REAPER_TYPED_OK;
}

/* Local handlers model a registered provider; this fixture does not link Pytyliki. */
static ReaperSaturationExportSpec export_spec(
    const char *contract_id,
    const char *operation_name,
    ReaperTypedHandler handler,
    uint32_t maturity,
    uint32_t transport,
    uint64_t effects,
    uint64_t capabilities) {
    static const ReaperTypedArgumentSpec arguments[] = {
        { .kind = REAPER_TYPED_I64 },
        { .kind = REAPER_TYPED_I64, .flags = REAPER_TYPED_ARGUMENT_OPTIONAL }
    };
    ReaperSaturationExportSpec spec;
    memset(&spec, 0, sizeof(spec));
    spec.contract_id = contract_id;
    spec.provider_repository = "Ivan-VHS/Pytyliki";
    spec.consumer_repository = "Ivan-VHS/Reaper";
    spec.source_revision = "0123456789abcdef0123456789abcdef01234567";
    spec.manifest_sha256 =
        "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    spec.abi_major = 1U;
    spec.abi_minor = 3U;
    spec.transport = transport;
    spec.maturity = maturity;
    spec.effects = effects;
    spec.operation.domain = "native.math";
    spec.operation.name = operation_name;
    spec.operation.abi_major = 1U;
    spec.operation.abi_minor = 3U;
    spec.operation.required_capabilities = capabilities;
    spec.operation.arguments = arguments;
    spec.operation.argument_count = 2U;
    spec.operation.result.kind = REAPER_TYPED_I64;
    spec.operation.handler = handler;
    return spec;
}

static void initialize(void) {
    assert(reaper_typed_registry_init(&typed_registry, typed_entries, 8U,
        typed_buckets, 16U, typed_strings, sizeof(typed_strings),
        typed_arguments, 16U) == REAPER_TYPED_OK);
    assert(reaper_saturation_registry_init(&saturation, &typed_registry,
        export_storage, 4U) == REAPER_SATURATION_OK);
}

static ReaperSaturationImportSpec import_spec(const char *contract_id) {
    ReaperSaturationImportSpec spec;
    memset(&spec, 0, sizeof(spec));
    spec.contract_id = contract_id;
    spec.provider_repository = "Ivan-VHS/Pytyliki";
    spec.consumer_repository = "Ivan-VHS/Reaper";
    spec.abi_major = 1U;
    spec.minimum_abi_minor = 2U;
    spec.transport = REAPER_SATURATION_TRANSPORT_C_ABI;
    spec.allowed_effects = 0U;
    spec.granted_effects = 0U;
    spec.granted_capabilities = UINT64_C(4);
    return spec;
}

static void test_registration_and_provenance(void) {
    ReaperTypedStatus typed_status = REAPER_TYPED_HANDLER_ERROR;
    ReaperSaturationExportSpec spec = export_spec(
        "pytyliki.math.add.v1", "add", add_values,
        REAPER_SATURATION_MATURITY_VERIFIED,
        REAPER_SATURATION_TRANSPORT_C_ABI, 0U, UINT64_C(4));
    assert(reaper_saturation_register_export(&saturation, &spec, &typed_status) ==
        REAPER_SATURATION_OK);
    assert(typed_status == REAPER_TYPED_OK);
    assert(reaper_saturation_export_count(&saturation) == 2U);

    {
        ReaperSaturationExportSpec file_read = export_spec(
            "pytyliki.fs.read.v1", "read_metadata", no_op,
            REAPER_SATURATION_MATURITY_VERIFIED,
            REAPER_SATURATION_TRANSPORT_C_ABI,
            REAPER_SATURATION_EFFECT_FILESYSTEM_READ, 0U);
        file_read.operation.arguments = NULL;
        file_read.operation.argument_count = 0U;
        file_read.operation.result.kind = REAPER_TYPED_VOID;
        assert(reaper_saturation_register_export(&saturation, &file_read, NULL) ==
            REAPER_SATURATION_OK);
    }

    assert(reaper_saturation_register_export(&saturation, &spec, &typed_status) ==
        REAPER_SATURATION_DUPLICATE);
    spec.contract_id = "pytyliki.math.bad-provenance.v1";
    spec.source_revision = "not-a-commit";
    assert(reaper_saturation_register_export(&saturation, &spec, &typed_status) ==
        REAPER_SATURATION_PROVENANCE_INVALID);
    assert(reaper_saturation_export_count(&saturation) == 1U);

}

static void test_binding_requires_sealed_verified_contract(void) {
    ReaperSaturationBinding binding;
    ReaperSaturationImportSpec request = import_spec("pytyliki.math.add.v1");
    ReaperSaturationExportSpec partial = export_spec(
        "pytyliki.math.partial.v1", "partial", NULL,
        REAPER_SATURATION_MATURITY_PARTIAL,
        REAPER_SATURATION_TRANSPORT_JSON, 0U, 0U);

    assert(reaper_saturation_bind(&saturation, &request, &binding) ==
        REAPER_SATURATION_NOT_SEALED);
    assert(reaper_saturation_register_export(&saturation, &partial, NULL) ==
        REAPER_SATURATION_OK);
    assert(reaper_saturation_registry_seal(&saturation) == REAPER_SATURATION_OK);
    assert(reaper_saturation_registry_seal(&saturation) == REAPER_SATURATION_OK);
    assert(reaper_saturation_bind(&saturation, &request, &binding) ==
        REAPER_SATURATION_OK);
    request.contract_id = "pytyliki.math.partial.v1";
    request.transport = REAPER_SATURATION_TRANSPORT_JSON;
    assert(reaper_saturation_bind(&saturation, &request, &binding) ==
        REAPER_SATURATION_NOT_VERIFIED);
    assert(reaper_saturation_register_export(&saturation, &partial, NULL) ==
        REAPER_SATURATION_REGISTRY_SEALED);
}

static void test_import_compatibility_and_effect_gates(void) {
    ReaperSaturationBinding binding;
    ReaperSaturationImportSpec request = import_spec("pytyliki.math.add.v1");

    request.provider_repository = "Ivan-VHS/OPlague";
    assert(reaper_saturation_bind(&saturation, &request, &binding) ==
        REAPER_SATURATION_NOT_FOUND);
    request = import_spec("pytyliki.math.add.v1");
    request.abi_major = 2U;
    assert(reaper_saturation_bind(&saturation, &request, &binding) ==
        REAPER_SATURATION_ABI_MISMATCH);
    request = import_spec("pytyliki.math.add.v1");
    request.minimum_abi_minor = 4U;
    assert(reaper_saturation_bind(&saturation, &request, &binding) ==
        REAPER_SATURATION_ABI_MISMATCH);
    request = import_spec("pytyliki.math.add.v1");
    request.transport = REAPER_SATURATION_TRANSPORT_JSON;
    assert(reaper_saturation_bind(&saturation, &request, &binding) ==
        REAPER_SATURATION_TRANSPORT_MISMATCH);
    request = import_spec("pytyliki.math.add.v1");
    request.granted_capabilities = 0U;
    assert(reaper_saturation_bind(&saturation, &request, &binding) ==
        REAPER_SATURATION_CAPABILITY_DENIED);
}

static void test_typed_invocation_and_effect_consent(void) {
    ReaperSaturationBinding binding;
    ReaperSaturationImportSpec request = import_spec("pytyliki.math.add.v1");
    ReaperTypedValue arguments[2] = { number(19), number(23) };
    ReaperTypedValue result = number(-1);
    const size_t before = handler_calls;

    assert(reaper_saturation_bind(&saturation, &request, &binding) ==
        REAPER_SATURATION_OK);
    assert(reaper_saturation_invoke(&saturation, &binding, arguments, 2U, &result) ==
        REAPER_TYPED_OK);
    assert(result.kind == REAPER_TYPED_I64 && result.as.i64 == 42);
    assert(handler_calls == before + 1U);
    assert(reaper_saturation_invoke(&saturation, &binding, arguments, 2U, NULL) ==
        REAPER_TYPED_INVALID_ARGUMENT);
}

static void test_nonzero_effects_need_explicit_allow_and_grant(void) {
    ReaperSaturationBinding binding;
    ReaperSaturationImportSpec request = import_spec("pytyliki.fs.read.v1");
    request.granted_effects = REAPER_SATURATION_EFFECT_FILESYSTEM_READ;
    assert(reaper_saturation_bind(&saturation, &request, &binding) ==
        REAPER_SATURATION_INVALID_ARGUMENT);
    request.granted_effects = 0U;
    assert(reaper_saturation_bind(&saturation, &request, &binding) ==
        REAPER_SATURATION_EFFECT_DENIED);
    request.allowed_effects = REAPER_SATURATION_EFFECT_FILESYSTEM_READ;
    assert(reaper_saturation_bind(&saturation, &request, &binding) ==
        REAPER_SATURATION_EFFECT_DENIED);
    request.granted_effects = REAPER_SATURATION_EFFECT_FILESYSTEM_READ;
    assert(reaper_saturation_bind(&saturation, &request, &binding) ==
        REAPER_SATURATION_OK);
}

static void test_unknown_flags_and_invalid_descriptors(void) {
    ReaperSaturationExportSpec spec = export_spec(
        "pytyliki.math.invalid.v1", "invalid", add_values,
        REAPER_SATURATION_MATURITY_VERIFIED,
        REAPER_SATURATION_TRANSPORT_C_ABI, UINT64_C(1) << 40U, 0U);
    assert(reaper_saturation_register_export(&saturation, &spec, NULL) ==
        REAPER_SATURATION_INVALID_ARGUMENT);
    spec.effects = 0U;
    spec.operation.abi_minor = 2U;
    assert(reaper_saturation_register_export(&saturation, &spec, NULL) ==
        REAPER_SATURATION_INVALID_ARGUMENT);
    spec.operation.abi_minor = 3U;
    spec.transport = REAPER_SATURATION_TRANSPORT_JSON;
    assert(reaper_saturation_register_export(&saturation, &spec, NULL) ==
        REAPER_SATURATION_INVALID_ARGUMENT);
}

static void test_binding_record_must_belong_to_registry(void) {
    ReaperSaturationBinding binding;
    ReaperSaturationImportSpec request = import_spec("pytyliki.math.add.v1");
    ReaperTypedValue argument = number(1);

    assert(reaper_saturation_bind(&saturation, &request, &binding) ==
        REAPER_SATURATION_OK);
    binding.export_record = &export_storage[3];
    assert(reaper_saturation_invoke(&saturation, &binding, &argument, 1U, NULL) ==
        REAPER_TYPED_INVALID_ARGUMENT);
}

int main(void) {
    initialize();
    test_registration_and_provenance();
    test_unknown_flags_and_invalid_descriptors();
    test_binding_requires_sealed_verified_contract();
    test_import_compatibility_and_effect_gates();
    test_typed_invocation_and_effect_consent();
    test_binding_record_must_belong_to_registry();
    test_nonzero_effects_need_explicit_allow_and_grant();
    puts("native mutual saturation tests: 7 groups passed");
    return 0;
}
