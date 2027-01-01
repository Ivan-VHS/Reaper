#define _XOPEN_SOURCE 700

#include "reaper/provider_runtime.h"
#include "reaper/sha256.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    ReaperProviderRuntime *runtime;
    const ReaperProviderIdentityV1 *identity;
} ReaperProviderRegistrationContext;

static void write_error(char *error, size_t capacity, const char *message) {
    if (error == NULL || capacity == 0U) return;
    (void)snprintf(error, capacity, "%s", message != NULL ? message : "");
}

static int valid_string(const char *value, size_t max_length) {
    size_t length = 0U;
    if (value == NULL) return 0;
    while (length <= max_length && value[length] != '\0') ++length;
    return length != 0U && length <= max_length;
}

static int valid_hex(const char *value, size_t expected_length) {
    if (value == NULL || strlen(value) != expected_length) return 0;
    for (size_t index = 0U; index < expected_length; ++index) {
        const char ch = value[index];
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) return 0;
    }
    return 1;
}

static int repository_slug(const char *repository, char *output, size_t capacity) {
    const char *slash;
    size_t length;
    if (!valid_string(repository, 95U)) return 0;
    slash = strrchr(repository, '/');
    if (slash == NULL || slash[1] == '\0') return 0;
    ++slash;
    length = strlen(slash);
    if (length == 0U || length >= capacity) return 0;
    for (size_t index = 0U; index < length; ++index) {
        const unsigned char ch = (unsigned char)slash[index];
        const int valid = (ch >= 'a' && ch <= 'z') ||
            (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' || ch == '.';
        if (!valid) return 0;
        output[index] = (char)ch;
    }
    output[length] = '\0';
    return 1;
}

static int32_t register_export_for_consumers(
    void *opaque,
    const ReaperProviderExportV1 *provider_export
) {
    ReaperProviderRegistrationContext *context = (ReaperProviderRegistrationContext *)opaque;
    const ReaperProviderIdentityV1 *identity;
    char provider_slug[96];
    int32_t result = REAPER_PROVIDER_SDK_OK;

    if (context == NULL || context->runtime == NULL || provider_export == NULL)
        return REAPER_PROVIDER_SDK_INVALID_ARGUMENT;
    identity = context->identity;
    if (identity == NULL || provider_export->struct_size < (uint32_t)sizeof(*provider_export) ||
        provider_export->operation == NULL ||
        !valid_string(provider_export->contract_suffix, 80U) ||
        !valid_string(provider_export->domain, 80U) ||
        !valid_string(provider_export->name, 80U) ||
        provider_export->abi_major == 0U ||
        provider_export->operation->abi_major != provider_export->abi_major ||
        provider_export->operation->abi_minor != provider_export->abi_minor ||
        provider_export->operation->handler == NULL ||
        !repository_slug(identity->repository, provider_slug, sizeof(provider_slug)))
        return REAPER_PROVIDER_SDK_INVALID_ARGUMENT;

    for (size_t index = 0U; index < identity->consumer_count; ++index) {
        const char *consumer = identity->consumers[index];
        char consumer_slug[96];
        char contract_id[REAPER_SATURATION_ID_CAPACITY];
        char operation_domain[REAPER_SATURATION_ID_CAPACITY];
        ReaperTypedOperationSpec operation = *provider_export->operation;
        ReaperSaturationExportSpec export_spec;

        if (!repository_slug(consumer, consumer_slug, sizeof(consumer_slug))) {
            context->runtime->failed = 1U;
            return REAPER_PROVIDER_SDK_INVALID_ARGUMENT;
        }
        const int contract_length = snprintf(
            contract_id, sizeof(contract_id), "%s.%s.%s.v%u",
            provider_slug, provider_export->contract_suffix, consumer_slug,
            (unsigned int)provider_export->abi_major);
        const int domain_length = snprintf(
            operation_domain, sizeof(operation_domain), "%s.%s.%s",
            provider_slug, consumer_slug, provider_export->domain);
        if (contract_length <= 0 || (size_t)contract_length >= sizeof(contract_id) ||
            domain_length <= 0 || (size_t)domain_length >= sizeof(operation_domain)) {
            context->runtime->failed = 1U;
            return REAPER_PROVIDER_SDK_INVALID_ARGUMENT;
        }

        operation.domain = operation_domain;
        operation.name = provider_export->name;
        operation.abi_major = provider_export->abi_major;
        operation.abi_minor = provider_export->abi_minor;

        memset(&export_spec, 0, sizeof(export_spec));
        export_spec.contract_id = contract_id;
        export_spec.provider_repository = identity->repository;
        export_spec.consumer_repository = consumer;
        export_spec.source_revision = identity->source_revision;
        export_spec.manifest_sha256 = identity->manifest_sha256;
        export_spec.abi_major = provider_export->abi_major;
        export_spec.abi_minor = provider_export->abi_minor;
        export_spec.transport = REAPER_SATURATION_TRANSPORT_C_ABI;
        export_spec.maturity = identity->maturity;
        export_spec.effects = provider_export->effects;
        export_spec.operation = operation;

        ReaperTypedStatus typed_status = REAPER_TYPED_OK;
        const ReaperSaturationStatus status = reaper_saturation_register_export(
            &context->runtime->saturation, &export_spec, &typed_status);
        if (status != REAPER_SATURATION_OK) {
            context->runtime->failed = 1U;
            return (int32_t)status;
        }
    }
    return result;
}

ReaperSaturationStatus reaper_provider_runtime_init(ReaperProviderRuntime *runtime) {
    ReaperTypedStatus typed_status;
    ReaperSaturationStatus saturation_status;
    if (runtime == NULL) return REAPER_SATURATION_INVALID_ARGUMENT;
    memset(runtime, 0, sizeof(*runtime));
    typed_status = reaper_typed_registry_init(
        &runtime->typed_registry,
        runtime->typed_entries,
        REAPER_PROVIDER_RUNTIME_MAX_EXPORTS,
        runtime->typed_buckets,
        REAPER_PROVIDER_RUNTIME_TYPED_BUCKETS,
        runtime->typed_strings,
        sizeof(runtime->typed_strings),
        runtime->typed_arguments,
        REAPER_PROVIDER_RUNTIME_ARGUMENTS
    );
    if (typed_status != REAPER_TYPED_OK) return REAPER_SATURATION_TYPED_REGISTRY_ERROR;
    saturation_status = reaper_saturation_registry_init(
        &runtime->saturation,
        &runtime->typed_registry,
        runtime->saturation_exports,
        REAPER_PROVIDER_RUNTIME_MAX_EXPORTS
    );
    if (saturation_status != REAPER_SATURATION_OK) return saturation_status;
    runtime->abi_version = REAPER_PROVIDER_RUNTIME_ABI_VERSION;
    runtime->initialized = 1U;
    return REAPER_SATURATION_OK;
}

ReaperSaturationStatus reaper_provider_runtime_load(
    ReaperProviderRuntime *runtime,
    const ReaperProviderManifestEntryV1 *entry,
    char *error,
    size_t error_capacity
) {
    ReaperNativeModule module = {0};
    ReaperProviderIdentityV1 identity;
    ReaperProviderRegistrationContext registration_context;
    ReaperProviderHostV1 host;
    ReaperProviderRegisterFnV1 register_fn = NULL;
    void *symbol;
    int loaded;

    if (runtime == NULL || runtime->initialized == 0U ||
        runtime->abi_version != REAPER_PROVIDER_RUNTIME_ABI_VERSION ||
        runtime->sealed != 0U || runtime->failed != 0U ||
        entry == NULL || entry->struct_size < (uint32_t)sizeof(*entry) ||
        entry->abi_version != REAPER_PROVIDER_SDK_ABI_VERSION ||
        runtime->module_count >= REAPER_PROVIDER_RUNTIME_MAX_MODULES ||
        !valid_string(entry->absolute_path, REAPER_NATIVE_MODULE_PATH_CAPACITY - 1U) ||
        !valid_string(entry->repository, 95U) ||
        !valid_hex(entry->artifact_sha256, REAPER_NATIVE_MODULE_SHA256_LENGTH) ||
        !valid_hex(entry->source_revision, REAPER_SATURATION_REVISION_LENGTH) ||
        !valid_hex(entry->manifest_sha256, REAPER_SATURATION_DIGEST_LENGTH) ||
        entry->consumers == NULL || entry->consumer_count == 0U ||
        entry->maturity < REAPER_SATURATION_MATURITY_IMPLEMENTED ||
        entry->maturity > REAPER_SATURATION_MATURITY_VERIFIED) {
        write_error(error, error_capacity, "invalid provider manifest entry or runtime state");
        return REAPER_SATURATION_INVALID_ARGUMENT;
    }

    loaded = reaper_native_module_open(
        &module, entry->absolute_path, entry->artifact_sha256, error, error_capacity);
    if (!loaded) return REAPER_SATURATION_PROVENANCE_INVALID;

    symbol = reaper_native_module_symbol(
        &module, REAPER_PROVIDER_SDK_ENTRYPOINT, error, error_capacity);
    if (symbol == NULL) {
        (void)reaper_native_module_close(&module);
        return REAPER_SATURATION_NOT_FOUND;
    }
    if (sizeof(register_fn) != sizeof(symbol)) {
        (void)reaper_native_module_close(&module);
        write_error(error, error_capacity, "host function-pointer size is incompatible with native symbol size");
        return REAPER_SATURATION_ABI_MISMATCH;
    }
    memcpy(&register_fn, &symbol, sizeof(register_fn));

    memset(&identity, 0, sizeof(identity));
    identity.struct_size = (uint32_t)sizeof(identity);
    identity.abi_version = REAPER_PROVIDER_SDK_ABI_VERSION;
    identity.repository = entry->repository;
    identity.source_revision = entry->source_revision;
    identity.artifact_sha256 = entry->artifact_sha256;
    identity.manifest_sha256 = entry->manifest_sha256;
    identity.maturity = entry->maturity;
    identity.consumers = entry->consumers;
    identity.consumer_count = entry->consumer_count;

    registration_context.runtime = runtime;
    registration_context.identity = &identity;
    host.struct_size = (uint32_t)sizeof(host);
    host.abi_version = REAPER_PROVIDER_SDK_ABI_VERSION;
    host.identity = &identity;
    host.context = &registration_context;
    host.register_export = register_export_for_consumers;

    const int32_t provider_status = register_fn(&host);
    if (provider_status != REAPER_PROVIDER_SDK_OK || runtime->failed != 0U) {
        (void)reaper_native_module_close(&module);
        write_error(error, error_capacity, "provider registration failed; runtime is fail-closed");
        runtime->failed = 1U;
        return REAPER_SATURATION_TYPED_REGISTRY_ERROR;
    }
    runtime->modules[runtime->module_count] = module;
    ++runtime->module_count;
    write_error(error, error_capacity, "");
    return REAPER_SATURATION_OK;
}

ReaperSaturationStatus reaper_provider_runtime_bootstrap(
    ReaperProviderRuntime *runtime,
    const ReaperProviderManifestEntryV1 *manifest_entries,
    size_t manifest_entry_count,
    char *error,
    size_t error_capacity
) {
    ReaperSaturationStatus status;
    if (runtime == NULL || manifest_entries == NULL || manifest_entry_count == 0U ||
        manifest_entry_count > REAPER_PROVIDER_RUNTIME_MAX_MODULES) {
        write_error(error, error_capacity, "invalid provider startup manifest");
        return REAPER_SATURATION_INVALID_ARGUMENT;
    }
    status = reaper_provider_runtime_init(runtime);
    if (status != REAPER_SATURATION_OK) {
        write_error(error, error_capacity, "provider runtime initialization failed");
        return status;
    }
    for (size_t index = 0U; index < manifest_entry_count; ++index) {
        status = reaper_provider_runtime_load(runtime, &manifest_entries[index], error, error_capacity);
        if (status != REAPER_SATURATION_OK) {
            reaper_provider_runtime_destroy(runtime);
            return status;
        }
    }
    status = reaper_provider_runtime_seal(runtime);
    if (status != REAPER_SATURATION_OK) {
        reaper_provider_runtime_destroy(runtime);
        write_error(error, error_capacity, "provider registry sealing failed");
        return status;
    }
    return REAPER_SATURATION_OK;
}

ReaperSaturationStatus reaper_provider_runtime_seal(ReaperProviderRuntime *runtime) {
    ReaperSaturationStatus status;
    if (runtime == NULL || runtime->initialized == 0U ||
        runtime->abi_version != REAPER_PROVIDER_RUNTIME_ABI_VERSION)
        return REAPER_SATURATION_INVALID_ARGUMENT;
    if (runtime->failed != 0U) return REAPER_SATURATION_TYPED_REGISTRY_ERROR;
    status = reaper_saturation_registry_seal(&runtime->saturation);
    if (status == REAPER_SATURATION_OK) runtime->sealed = 1U;
    return status;
}

ReaperSaturationStatus reaper_provider_runtime_bind(
    const ReaperProviderRuntime *runtime,
    const char *contract_id,
    const char *provider_repository,
    const char *consumer_repository,
    uint16_t abi_major,
    uint16_t minimum_abi_minor,
    uint64_t allowed_effects,
    uint64_t granted_effects,
    uint64_t granted_capabilities,
    ReaperSaturationBinding *binding
) {
    ReaperSaturationImportSpec import_spec;
    if (runtime == NULL || runtime->initialized == 0U ||
        runtime->abi_version != REAPER_PROVIDER_RUNTIME_ABI_VERSION ||
        runtime->sealed == 0U || contract_id == NULL ||
        provider_repository == NULL || consumer_repository == NULL)
        return REAPER_SATURATION_NOT_SEALED;
    memset(&import_spec, 0, sizeof(import_spec));
    import_spec.contract_id = contract_id;
    import_spec.provider_repository = provider_repository;
    import_spec.consumer_repository = consumer_repository;
    import_spec.abi_major = abi_major;
    import_spec.minimum_abi_minor = minimum_abi_minor;
    import_spec.transport = REAPER_SATURATION_TRANSPORT_C_ABI;
    import_spec.allowed_effects = allowed_effects;
    import_spec.granted_effects = granted_effects;
    import_spec.granted_capabilities = granted_capabilities;
    return reaper_saturation_bind(&runtime->saturation, &import_spec, binding);
}

ReaperTypedStatus reaper_provider_runtime_invoke(
    const ReaperProviderRuntime *runtime,
    const ReaperSaturationBinding *binding,
    const ReaperTypedValue *arguments,
    size_t argument_count,
    ReaperTypedValue *result
) {
    if (runtime == NULL || runtime->initialized == 0U ||
        runtime->sealed == 0U || runtime->failed != 0U)
        return REAPER_TYPED_ACCESS_DENIED;
    return reaper_saturation_invoke(
        &runtime->saturation, binding, arguments, argument_count, result);
}

static ReaperSaturationStatus provider_client_bind(
    void *context, const char *contract_id, const char *provider_repository,
    const char *consumer_repository, uint16_t abi_major, uint16_t minimum_abi_minor,
    uint64_t allowed_effects, uint64_t granted_effects,
    uint64_t granted_capabilities, ReaperSaturationBinding *binding
) {
    return reaper_provider_runtime_bind((const ReaperProviderRuntime *)context,
        contract_id, provider_repository, consumer_repository, abi_major,
        minimum_abi_minor, allowed_effects, granted_effects, granted_capabilities, binding);
}
static ReaperTypedStatus provider_client_invoke(
    void *context, const ReaperSaturationBinding *binding,
    const ReaperTypedValue *arguments, size_t argument_count, ReaperTypedValue *result
) {
    return reaper_provider_runtime_invoke((const ReaperProviderRuntime *)context,
        binding, arguments, argument_count, result);
}
ReaperSaturationStatus reaper_provider_runtime_get_client(
    ReaperProviderRuntime *runtime, ReaperProviderClientV1 *client
) {
    if (runtime == NULL || client == NULL || runtime->initialized == 0U ||
        runtime->abi_version != REAPER_PROVIDER_RUNTIME_ABI_VERSION)
        return REAPER_SATURATION_INVALID_ARGUMENT;
    client->struct_size = (uint32_t)sizeof(*client);
    client->abi_version = REAPER_PROVIDER_CLIENT_ABI_VERSION;
    client->context = runtime;
    client->bind = provider_client_bind;
    client->invoke = provider_client_invoke;
    return REAPER_SATURATION_OK;
}

void reaper_provider_runtime_destroy(ReaperProviderRuntime *runtime) {
    if (runtime == NULL || runtime->initialized == 0U) return;
    for (size_t index = runtime->module_count; index > 0U; --index) {
        (void)reaper_native_module_close(&runtime->modules[index - 1U]);
    }
    memset(runtime, 0, sizeof(*runtime));
}

size_t reaper_provider_runtime_module_count(const ReaperProviderRuntime *runtime) {
    return runtime == NULL || runtime->initialized == 0U ? 0U : runtime->module_count;
}

size_t reaper_provider_runtime_export_count(const ReaperProviderRuntime *runtime) {
    return runtime == NULL || runtime->initialized == 0U ? 0U :
        reaper_saturation_export_count(&runtime->saturation);
}
