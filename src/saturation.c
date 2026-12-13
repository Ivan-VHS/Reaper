#include "reaper/saturation.h"

#include <string.h>

static size_t bounded_length(const char *value, size_t capacity) {
    size_t length = 0U;
    if (value == NULL) return capacity;
    while (length < capacity && value[length] != '\0') ++length;
    return length;
}

static int valid_token(const char *value, size_t capacity) {
    const size_t length = bounded_length(value, capacity);
    if (length == 0U || length >= capacity) return 0;
    for (size_t i = 0U; i < length; ++i) {
        const unsigned char ch = (unsigned char)value[i];
        const int valid = (ch >= (unsigned char)'a' && ch <= (unsigned char)'z') ||
            (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z') ||
            (ch >= (unsigned char)'0' && ch <= (unsigned char)'9') ||
            ch == (unsigned char)'.' || ch == (unsigned char)'_' ||
            ch == (unsigned char)'-';
        if (!valid) return 0;
    }
    return 1;
}

static int valid_repository(const char *value) {
    const size_t length = bounded_length(value, REAPER_SATURATION_REPOSITORY_CAPACITY);
    size_t slash_count = 0U;
    if (length < 3U || length >= REAPER_SATURATION_REPOSITORY_CAPACITY) return 0;
    for (size_t i = 0U; i < length; ++i) {
        const unsigned char ch = (unsigned char)value[i];
        if (ch == (unsigned char)'/') {
            ++slash_count;
            if (i == 0U || i + 1U == length) return 0;
        } else {
            const int valid = (ch >= (unsigned char)'a' && ch <= (unsigned char)'z') ||
                (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z') ||
                (ch >= (unsigned char)'0' && ch <= (unsigned char)'9') ||
                ch == (unsigned char)'.' || ch == (unsigned char)'_' ||
                ch == (unsigned char)'-';
            if (!valid) return 0;
        }
    }
    return slash_count == 1U;
}

static int valid_hex(const char *value, size_t expected_length) {
    if (value == NULL || bounded_length(value, expected_length + 1U) != expected_length)
        return 0;
    for (size_t i = 0U; i < expected_length; ++i) {
        const unsigned char ch = (unsigned char)value[i];
        const int valid = (ch >= (unsigned char)'0' && ch <= (unsigned char)'9') ||
            (ch >= (unsigned char)'a' && ch <= (unsigned char)'f') ||
            (ch >= (unsigned char)'A' && ch <= (unsigned char)'F');
        if (!valid) return 0;
    }
    return 1;
}

static int copy_field(char *destination, size_t capacity, const char *source) {
    const size_t length = bounded_length(source, capacity);
    if (source == NULL || length == 0U || length >= capacity) return 0;
    memcpy(destination, source, length + 1U);
    return 1;
}

static int valid_transport(uint32_t transport) {
    return transport >= (uint32_t)REAPER_SATURATION_TRANSPORT_C_ABI &&
        transport <= (uint32_t)REAPER_SATURATION_TRANSPORT_SOURCE_METADATA;
}

static int valid_maturity(uint32_t maturity) {
    return maturity >= (uint32_t)REAPER_SATURATION_MATURITY_PLANNED &&
        maturity <= (uint32_t)REAPER_SATURATION_MATURITY_VERIFIED;
}

static const ReaperSaturationExport *find_export(
    const ReaperSaturationRegistry *registry, const char *contract_id) {
    for (size_t i = 0U; i < registry->count; ++i) {
        if (strcmp(registry->exports[i].contract_id, contract_id) == 0)
            return &registry->exports[i];
    }
    return NULL;
}

static int owns_export(const ReaperSaturationRegistry *registry,
                       const ReaperSaturationExport *candidate) {
    for (size_t i = 0U; i < registry->count; ++i) {
        if (&registry->exports[i] == candidate) return 1;
    }
    return 0;
}

ReaperSaturationStatus reaper_saturation_registry_init(
    ReaperSaturationRegistry *registry,
    ReaperTypedRegistry *typed_registry,
    ReaperSaturationExport *exports,
    size_t export_capacity) {
    if (registry == NULL || typed_registry == NULL || exports == NULL ||
        typed_registry->abi_version != REAPER_TYPED_REGISTRY_ABI_VERSION ||
        export_capacity == 0U || export_capacity > REAPER_SATURATION_MAX_EXPORTS)
        return REAPER_SATURATION_INVALID_ARGUMENT;

    memset(exports, 0, export_capacity * sizeof(*exports));
    registry->typed_registry = typed_registry;
    registry->exports = exports;
    registry->capacity = export_capacity;
    registry->count = 0U;
    registry->abi_version = REAPER_SATURATION_ABI_VERSION;
    registry->sealed = 0U;
    return REAPER_SATURATION_OK;
}

ReaperSaturationStatus reaper_saturation_register_export(
    ReaperSaturationRegistry *registry,
    const ReaperSaturationExportSpec *export_spec,
    ReaperTypedStatus *typed_status) {
    ReaperSaturationExport candidate;
    ReaperTypedStatus registration_status;

    if (typed_status != NULL) *typed_status = REAPER_TYPED_OK;
    if (registry == NULL || registry->abi_version != REAPER_SATURATION_ABI_VERSION ||
        export_spec == NULL || registry->typed_registry == NULL ||
        registry->exports == NULL) return REAPER_SATURATION_INVALID_ARGUMENT;
    if (registry->sealed != 0U || registry->typed_registry->sealed != 0U)
        return REAPER_SATURATION_REGISTRY_SEALED;
    if (registry->count >= registry->capacity) return REAPER_SATURATION_FULL;

    if (!valid_token(export_spec->contract_id, REAPER_SATURATION_ID_CAPACITY) ||
        !valid_repository(export_spec->provider_repository) ||
        !valid_repository(export_spec->consumer_repository) ||
        !valid_hex(export_spec->source_revision, REAPER_SATURATION_REVISION_LENGTH) ||
        !valid_hex(export_spec->manifest_sha256, REAPER_SATURATION_DIGEST_LENGTH))
        return REAPER_SATURATION_PROVENANCE_INVALID;
    if (!valid_transport(export_spec->transport) ||
        !valid_maturity(export_spec->maturity) ||
        (export_spec->effects & ~REAPER_SATURATION_EFFECT_ALL) != 0U)
        return REAPER_SATURATION_INVALID_ARGUMENT;
    if (export_spec->abi_major == 0U ||
        export_spec->operation.abi_major != export_spec->abi_major ||
        export_spec->operation.abi_minor != export_spec->abi_minor ||
        !valid_token(export_spec->operation.domain, REAPER_SATURATION_ID_CAPACITY) ||
        !valid_token(export_spec->operation.name, REAPER_SATURATION_ID_CAPACITY))
        return REAPER_SATURATION_INVALID_ARGUMENT;
    if (export_spec->maturity == (uint32_t)REAPER_SATURATION_MATURITY_VERIFIED &&
        (export_spec->operation.handler == NULL ||
         export_spec->transport != (uint32_t)REAPER_SATURATION_TRANSPORT_C_ABI))
        return REAPER_SATURATION_INVALID_ARGUMENT;
    if (find_export(registry, export_spec->contract_id) != NULL)
        return REAPER_SATURATION_DUPLICATE;

    memset(&candidate, 0, sizeof(candidate));
    if (!copy_field(candidate.contract_id, sizeof(candidate.contract_id),
                    export_spec->contract_id) ||
        !copy_field(candidate.provider_repository, sizeof(candidate.provider_repository),
                    export_spec->provider_repository) ||
        !copy_field(candidate.consumer_repository, sizeof(candidate.consumer_repository),
                    export_spec->consumer_repository) ||
        !copy_field(candidate.source_revision, sizeof(candidate.source_revision),
                    export_spec->source_revision) ||
        !copy_field(candidate.manifest_sha256, sizeof(candidate.manifest_sha256),
                    export_spec->manifest_sha256) ||
        !copy_field(candidate.operation_domain, sizeof(candidate.operation_domain),
                    export_spec->operation.domain) ||
        !copy_field(candidate.operation_name, sizeof(candidate.operation_name),
                    export_spec->operation.name))
        return REAPER_SATURATION_INVALID_ARGUMENT;

    candidate.abi_major = export_spec->abi_major;
    candidate.abi_minor = export_spec->abi_minor;
    candidate.transport = export_spec->transport;
    candidate.maturity = export_spec->maturity;
    candidate.effects = export_spec->effects;
    candidate.required_capabilities = export_spec->operation.required_capabilities;

    registration_status = reaper_typed_registry_register(
        registry->typed_registry, &export_spec->operation);
    if (typed_status != NULL) *typed_status = registration_status;
    if (registration_status != REAPER_TYPED_OK)
        return REAPER_SATURATION_TYPED_REGISTRY_ERROR;

    registry->exports[registry->count] = candidate;
    ++registry->count;
    return REAPER_SATURATION_OK;
}

ReaperSaturationStatus reaper_saturation_registry_seal(
    ReaperSaturationRegistry *registry) {
    ReaperTypedStatus status;
    if (registry == NULL || registry->abi_version != REAPER_SATURATION_ABI_VERSION ||
        registry->typed_registry == NULL) return REAPER_SATURATION_INVALID_ARGUMENT;
    if (registry->sealed != 0U) return REAPER_SATURATION_OK;
    status = reaper_typed_registry_seal(registry->typed_registry);
    if (status != REAPER_TYPED_OK) return REAPER_SATURATION_TYPED_REGISTRY_ERROR;
    registry->sealed = 1U;
    return REAPER_SATURATION_OK;
}

ReaperSaturationStatus reaper_saturation_bind(
    const ReaperSaturationRegistry *registry,
    const ReaperSaturationImportSpec *import_spec,
    ReaperSaturationBinding *binding) {
    const ReaperSaturationExport *export_record;

    if (registry == NULL || registry->abi_version != REAPER_SATURATION_ABI_VERSION ||
        import_spec == NULL || binding == NULL || registry->typed_registry == NULL ||
        !valid_token(import_spec->contract_id, REAPER_SATURATION_ID_CAPACITY) ||
        !valid_repository(import_spec->provider_repository) ||
        !valid_repository(import_spec->consumer_repository) ||
        import_spec->abi_major == 0U || !valid_transport(import_spec->transport) ||
        (import_spec->allowed_effects & ~REAPER_SATURATION_EFFECT_ALL) != 0U ||
        (import_spec->granted_effects & ~REAPER_SATURATION_EFFECT_ALL) != 0U ||
        (import_spec->granted_effects & ~import_spec->allowed_effects) != 0U)
        return REAPER_SATURATION_INVALID_ARGUMENT;
    if (registry->sealed == 0U || registry->typed_registry->sealed == 0U)
        return REAPER_SATURATION_NOT_SEALED;

    export_record = find_export(registry, import_spec->contract_id);
    if (export_record == NULL) return REAPER_SATURATION_NOT_FOUND;
    if (strcmp(export_record->provider_repository, import_spec->provider_repository) != 0 ||
        strcmp(export_record->consumer_repository, import_spec->consumer_repository) != 0)
        return REAPER_SATURATION_NOT_FOUND;
    if (export_record->maturity != (uint32_t)REAPER_SATURATION_MATURITY_VERIFIED)
        return REAPER_SATURATION_NOT_VERIFIED;
    if (export_record->abi_major != import_spec->abi_major ||
        export_record->abi_minor < import_spec->minimum_abi_minor)
        return REAPER_SATURATION_ABI_MISMATCH;
    if (export_record->transport != import_spec->transport)
        return REAPER_SATURATION_TRANSPORT_MISMATCH;
    if ((export_record->effects & ~import_spec->allowed_effects) != 0U ||
        (export_record->effects & ~import_spec->granted_effects) != 0U)
        return REAPER_SATURATION_EFFECT_DENIED;
    if ((export_record->required_capabilities & ~import_spec->granted_capabilities) != 0U)
        return REAPER_SATURATION_CAPABILITY_DENIED;

    binding->owner = registry;
    binding->export_record = export_record;
    binding->granted_effects = import_spec->granted_effects;
    binding->granted_capabilities = import_spec->granted_capabilities;
    binding->minimum_abi_minor = import_spec->minimum_abi_minor;
    return REAPER_SATURATION_OK;
}

ReaperTypedStatus reaper_saturation_invoke(
    const ReaperSaturationRegistry *registry,
    const ReaperSaturationBinding *binding,
    const ReaperTypedValue *arguments,
    size_t argument_count,
    ReaperTypedValue *result) {
    const ReaperSaturationExport *record;

    if (registry == NULL || binding == NULL ||
        registry->abi_version != REAPER_SATURATION_ABI_VERSION ||
        registry->sealed == 0U || registry->typed_registry == NULL ||
        binding->owner != registry || binding->export_record == NULL)
        return REAPER_TYPED_INVALID_ARGUMENT;

    if (!owns_export(registry, binding->export_record))
        return REAPER_TYPED_INVALID_ARGUMENT;
    record = binding->export_record;
    if (find_export(registry, record->contract_id) != record ||
        record->maturity != (uint32_t)REAPER_SATURATION_MATURITY_VERIFIED ||
        (record->effects & ~binding->granted_effects) != 0U ||
        (record->required_capabilities & ~binding->granted_capabilities) != 0U)
        return REAPER_TYPED_ACCESS_DENIED;

    return reaper_typed_registry_invoke(
        registry->typed_registry,
        record->operation_domain,
        record->operation_name,
        record->abi_major,
        binding->minimum_abi_minor,
        binding->granted_capabilities,
        arguments,
        argument_count,
        result);
}

size_t reaper_saturation_export_count(const ReaperSaturationRegistry *registry) {
    return registry == NULL || registry->abi_version != REAPER_SATURATION_ABI_VERSION ?
        0U : registry->count;
}

const char *reaper_saturation_status_name(ReaperSaturationStatus status) {
    switch (status) {
        case REAPER_SATURATION_OK: return "ok";
        case REAPER_SATURATION_INVALID_ARGUMENT: return "invalid_argument";
        case REAPER_SATURATION_FULL: return "full";
        case REAPER_SATURATION_DUPLICATE: return "duplicate";
        case REAPER_SATURATION_NOT_FOUND: return "not_found";
        case REAPER_SATURATION_NOT_SEALED: return "not_sealed";
        case REAPER_SATURATION_REGISTRY_SEALED: return "registry_sealed";
        case REAPER_SATURATION_NOT_VERIFIED: return "not_verified";
        case REAPER_SATURATION_ABI_MISMATCH: return "abi_mismatch";
        case REAPER_SATURATION_TRANSPORT_MISMATCH: return "transport_mismatch";
        case REAPER_SATURATION_EFFECT_DENIED: return "effect_denied";
        case REAPER_SATURATION_CAPABILITY_DENIED: return "capability_denied";
        case REAPER_SATURATION_PROVENANCE_INVALID: return "provenance_invalid";
        case REAPER_SATURATION_TYPED_REGISTRY_ERROR: return "typed_registry_error";
        default: return "unknown_status";
    }
}
