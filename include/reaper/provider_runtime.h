#ifndef REAPER_PROVIDER_RUNTIME_H
#define REAPER_PROVIDER_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#include "reaper/native_module.h"
#include "reaper/saturation.h"
#include "reaper/provider_sdk_v1.h"
#include "reaper/provider_client_v1.h"

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_PROVIDER_RUNTIME_ABI_VERSION UINT32_C(1)
#define REAPER_PROVIDER_RUNTIME_MAX_MODULES 16U
#define REAPER_PROVIDER_RUNTIME_MAX_EXPORTS 256U
#define REAPER_PROVIDER_RUNTIME_TYPED_BUCKETS 512U
#define REAPER_PROVIDER_RUNTIME_STRING_BYTES 65536U
#define REAPER_PROVIDER_RUNTIME_ARGUMENTS 8192U

typedef struct ReaperProviderManifestEntryV1 {
    uint32_t struct_size;
    uint32_t abi_version;
    const char *absolute_path;
    const char *artifact_sha256;
    const char *repository;
    const char *source_revision;
    const char *manifest_sha256;
    uint32_t maturity;
    const char *const *consumers;
    size_t consumer_count;
} ReaperProviderManifestEntryV1;

typedef struct ReaperProviderRuntime {
    ReaperTypedRegistry typed_registry;
    ReaperTypedEntry typed_entries[REAPER_PROVIDER_RUNTIME_MAX_EXPORTS];
    size_t typed_buckets[REAPER_PROVIDER_RUNTIME_TYPED_BUCKETS];
    char typed_strings[REAPER_PROVIDER_RUNTIME_STRING_BYTES];
    ReaperTypedArgumentSpec typed_arguments[REAPER_PROVIDER_RUNTIME_ARGUMENTS];
    ReaperSaturationExport saturation_exports[REAPER_PROVIDER_RUNTIME_MAX_EXPORTS];
    ReaperSaturationRegistry saturation;
    ReaperNativeModule modules[REAPER_PROVIDER_RUNTIME_MAX_MODULES];
    size_t module_count;
    uint32_t abi_version;
    uint8_t initialized;
    uint8_t sealed;
    uint8_t failed;
} ReaperProviderRuntime;

ReaperSaturationStatus reaper_provider_runtime_init(ReaperProviderRuntime *runtime);
ReaperSaturationStatus reaper_provider_runtime_load(
    ReaperProviderRuntime *runtime,
    const ReaperProviderManifestEntryV1 *manifest_entry,
    char *error,
    size_t error_capacity
);
ReaperSaturationStatus reaper_provider_runtime_seal(ReaperProviderRuntime *runtime);
ReaperSaturationStatus reaper_provider_runtime_bootstrap(
    ReaperProviderRuntime *runtime,
    const ReaperProviderManifestEntryV1 *manifest_entries,
    size_t manifest_entry_count,
    char *error,
    size_t error_capacity
);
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
);
ReaperSaturationStatus reaper_provider_runtime_get_client(ReaperProviderRuntime *runtime, ReaperProviderClientV1 *client);
ReaperTypedStatus reaper_provider_runtime_invoke(
    const ReaperProviderRuntime *runtime,
    const ReaperSaturationBinding *binding,
    const ReaperTypedValue *arguments,
    size_t argument_count,
    ReaperTypedValue *result
);

/* Close native modules only after the host has stopped all active provider calls. */
void reaper_provider_runtime_destroy(ReaperProviderRuntime *runtime);
size_t reaper_provider_runtime_module_count(const ReaperProviderRuntime *runtime);
size_t reaper_provider_runtime_export_count(const ReaperProviderRuntime *runtime);

#ifdef __cplusplus
}
#endif

#endif
