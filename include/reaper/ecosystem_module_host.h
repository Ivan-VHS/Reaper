#ifndef REAPER_ECOSYSTEM_MODULE_HOST_H
#define REAPER_ECOSYSTEM_MODULE_HOST_H

/*
 * Reaper-internal module loader for first-party ecosystem providers.
 * Modules execute trusted native code in-process; a SHA-256 pin protects
 * artifact integrity but does not authenticate the publisher or sandbox code.
 */

#include "reaper/ecosystem_provider.h"
#include "reaper/native_module.h"

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_ECOSYSTEM_MODULE_HOST_ABI_VERSION UINT32_C(1)
#define REAPER_ECOSYSTEM_MODULE_SYMBOL_CAPACITY 128U

typedef struct ReaperEcosystemLoadedProviderV1 {
    ReaperNativeModule module;
    ReaperEcosystemProviderDescriptorV1 descriptor;
    char repository_id[REAPER_ECOSYSTEM_REPO_ID_CAPACITY];
    uint32_t loaded;
} ReaperEcosystemLoadedProviderV1;

typedef struct ReaperEcosystemModuleHostV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    size_t module_count;
    ReaperEcosystemLoadedProviderV1 modules[REAPER_ECOSYSTEM_MAX_PROVIDERS];
} ReaperEcosystemModuleHostV1;

void rpr_ecosystem_module_host_init_v1(ReaperEcosystemModuleHostV1 *host);

/*
 * Loads an absolute native module only when its bytes match expected_sha256,
 * resolves initializer_symbol, verifies the initializer's repository identity
 * and registers its descriptor into the supplied canonical registry.
 *
 * Call only during startup, before concurrent provider dispatch begins.
 */
ReaperEcosystemStatus rpr_ecosystem_provider_module_load_v1(
    ReaperEcosystemModuleHostV1 *host,
    ReaperEcosystemRegistryV1 *registry,
    const char *repository_id,
    const char *absolute_path,
    const char expected_sha256[REAPER_NATIVE_MODULE_SHA256_LENGTH + 1U],
    const char *initializer_symbol,
    void *provider_host_context,
    char *error,
    size_t error_capacity
);

/*
 * Release is a shutdown operation. Caller must first quiesce every provider
 * invocation. It clears the registry before closing modules so no stale
 * function pointer remains reachable through the registry.
 */
ReaperEcosystemStatus rpr_ecosystem_module_host_release_v1(
    ReaperEcosystemModuleHostV1 *host,
    ReaperEcosystemRegistryV1 *registry
);

#ifdef __cplusplus
}
#endif

#endif /* REAPER_ECOSYSTEM_MODULE_HOST_H */
