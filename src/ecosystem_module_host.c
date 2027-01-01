#include "reaper/ecosystem_module_host.h"

#include <stdio.h>
#include <string.h>

static void set_error(char *error, size_t capacity, const char *message) {
    if (error != NULL && capacity > 0U) {
        (void)snprintf(error, capacity, "%s", message != NULL ? message : "");
    }
}

static int absolute_module_path_valid(const char *path) {
    if (path == NULL || path[0] == '\0') return 0;
#if defined(_WIN32)
    if (path[0] == '\\' && path[1] == '\\') return 1;
    return (((path[0] >= 'A' && path[0] <= 'Z') ||
             (path[0] >= 'a' && path[0] <= 'z')) &&
            path[1] == ':' && (path[2] == '\\' || path[2] == '/'));
#else
    return path[0] == '/';
#endif
}

static int repository_id_valid(const char *repository_id) {
    const ReaperEcosystemPeerInfoV1 *peer;
    size_t length;

    if (repository_id == NULL) return 0;
    length = strlen(repository_id);
    if (length == 0U || length >= REAPER_ECOSYSTEM_REPO_ID_CAPACITY) return 0;
    peer = rpr_ecosystem_peer_find(repository_id);
    return peer != NULL;
}

static int host_valid(const ReaperEcosystemModuleHostV1 *host) {
    return host != NULL &&
        host->abi_version == REAPER_ECOSYSTEM_MODULE_HOST_ABI_VERSION &&
        host->struct_size >= (uint32_t)sizeof(*host) &&
        host->module_count <= REAPER_ECOSYSTEM_MAX_PROVIDERS;
}

void rpr_ecosystem_module_host_init_v1(ReaperEcosystemModuleHostV1 *host) {
    if (host == NULL) return;
    memset(host, 0, sizeof(*host));
    host->abi_version = REAPER_ECOSYSTEM_MODULE_HOST_ABI_VERSION;
    host->struct_size = (uint32_t)sizeof(*host);
}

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
) {
    size_t index;
    size_t symbol_length;
    ReaperEcosystemLoadedProviderV1 *slot = NULL;
    ReaperEcosystemProviderInitFn initializer = NULL;
    ReaperEcosystemStatus status;
    void *symbol;

    if (!host_valid(host) || registry == NULL ||
        registry->abi_version != REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION ||
        registry->struct_size < (uint32_t)sizeof(*registry) ||
        registry->provider_count > REAPER_ECOSYSTEM_MAX_PROVIDERS ||
        !repository_id_valid(repository_id) ||
        !absolute_module_path_valid(absolute_path) ||
        expected_sha256 == NULL || initializer_symbol == NULL ||
        initializer_symbol[0] == '\0') {
        set_error(error, error_capacity, "invalid module host, registry, repository, path or initializer");
        return REAPER_ECOSYSTEM_INVALID_ARGUMENT;
    }

    symbol_length = strlen(initializer_symbol);
    if (symbol_length >= REAPER_ECOSYSTEM_MODULE_SYMBOL_CAPACITY) {
        set_error(error, error_capacity, "provider initializer symbol is too long");
        return REAPER_ECOSYSTEM_INVALID_ARGUMENT;
    }
    if (rpr_ecosystem_provider_is_registered(registry, repository_id)) {
        set_error(error, error_capacity, "provider is already registered");
        return REAPER_ECOSYSTEM_DUPLICATE_PROVIDER;
    }
    if (host->module_count >= REAPER_ECOSYSTEM_MAX_PROVIDERS) {
        set_error(error, error_capacity, "provider module host is full");
        return REAPER_ECOSYSTEM_REGISTRY_FULL;
    }
    for (index = 0U; index < REAPER_ECOSYSTEM_MAX_PROVIDERS; ++index) {
        if (host->modules[index].loaded == 0U) {
            slot = &host->modules[index];
            break;
        }
    }
    if (slot == NULL) {
        set_error(error, error_capacity, "provider module slots are exhausted");
        return REAPER_ECOSYSTEM_REGISTRY_FULL;
    }

    memset(slot, 0, sizeof(*slot));
    if (!reaper_native_module_open(
            &slot->module, absolute_path, expected_sha256,
            error, error_capacity)) {
        memset(slot, 0, sizeof(*slot));
        return REAPER_ECOSYSTEM_PROVIDER_UNAVAILABLE;
    }

    symbol = reaper_native_module_symbol(
        &slot->module, initializer_symbol, error, error_capacity
    );
    if (symbol == NULL) {
        (void)reaper_native_module_close(&slot->module);
        memset(slot, 0, sizeof(*slot));
        return REAPER_ECOSYSTEM_PROVIDER_UNAVAILABLE;
    }

    /*
     * The platform loader exposes symbols as void*. The supported native
     * module ABI requires object/function pointer representations to match.
     * memcpy avoids an ISO C object-pointer/function-pointer cast.
     */
    _Static_assert(
        sizeof(initializer) == sizeof(symbol),
        "native module ABI requires equal function and object pointer sizes"
    );
    memcpy(&initializer, &symbol, sizeof(initializer));
    if (initializer == NULL) {
        (void)reaper_native_module_close(&slot->module);
        memset(slot, 0, sizeof(*slot));
        set_error(error, error_capacity, "provider initializer symbol is invalid");
        return REAPER_ECOSYSTEM_PROVIDER_UNAVAILABLE;
    }

    memset(&slot->descriptor, 0, sizeof(slot->descriptor));
    status = initializer(provider_host_context, &slot->descriptor);
    if (status != REAPER_ECOSYSTEM_OK) {
        (void)reaper_native_module_close(&slot->module);
        memset(slot, 0, sizeof(*slot));
        set_error(error, error_capacity, "provider initializer rejected its host context");
        return status;
    }
    if (slot->descriptor.repository_id == NULL ||
        strcmp(slot->descriptor.repository_id, repository_id) != 0) {
        (void)reaper_native_module_close(&slot->module);
        memset(slot, 0, sizeof(*slot));
        set_error(error, error_capacity, "provider initializer repository identity does not match the requested owner");
        return REAPER_ECOSYSTEM_CAPABILITY_DENIED;
    }

    status = rpr_ecosystem_provider_register(registry, &slot->descriptor);
    if (status != REAPER_ECOSYSTEM_OK) {
        (void)reaper_native_module_close(&slot->module);
        memset(slot, 0, sizeof(*slot));
        set_error(error, error_capacity, "provider descriptor failed ABI, ownership or capability registration");
        return status;
    }

    memcpy(slot->repository_id, repository_id, strlen(repository_id) + 1U);
    slot->loaded = 1U;
    host->module_count++;
    set_error(error, error_capacity, "");
    return REAPER_ECOSYSTEM_OK;
}

ReaperEcosystemStatus rpr_ecosystem_module_host_release_v1(
    ReaperEcosystemModuleHostV1 *host,
    ReaperEcosystemRegistryV1 *registry
) {
    size_t index;
    size_t remaining = 0U;
    int close_failed = 0;

    if (!host_valid(host) || registry == NULL ||
        registry->abi_version != REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION ||
        registry->struct_size < (uint32_t)sizeof(*registry)) {
        return REAPER_ECOSYSTEM_INVALID_ARGUMENT;
    }

    /* The caller promises all callbacks are quiescent before this shutdown. */
    rpr_ecosystem_registry_init(registry);
    for (index = REAPER_ECOSYSTEM_MAX_PROVIDERS; index > 0U; --index) {
        ReaperEcosystemLoadedProviderV1 *slot = &host->modules[index - 1U];
        if (slot->loaded == 0U) continue;
        if (reaper_native_module_close(&slot->module)) {
            memset(slot, 0, sizeof(*slot));
        } else {
            close_failed = 1;
            remaining++;
        }
    }
    host->module_count = remaining;
    if (close_failed) return REAPER_ECOSYSTEM_PROVIDER_FAILURE;
    memset(host->modules, 0, sizeof(host->modules));
    host->module_count = 0U;
    return REAPER_ECOSYSTEM_OK;
}
