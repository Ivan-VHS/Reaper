#include "reaper/resource_runtime.h"

#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

typedef enum resource_slot_state {
    RESOURCE_SLOT_FREE = 0,
    RESOURCE_SLOT_OPEN = 1,
    RESOURCE_SLOT_CLOSING = 2
} resource_slot_state_t;

typedef struct resource_slot {
    uint64_t generation;
    uint32_t type_tag;
    uint32_t rights;
    uint32_t flags;
    size_t borrow_count;
    size_t exclusive_borrow_count;
    resource_slot_state_t state;
    void *payload;
} resource_slot_t;

typedef struct resource_borrow_entry {
    uint64_t lease_id;
    uint64_t generation;
    size_t slot_index;
    uint32_t mode;
    int active;
} resource_borrow_entry_t;

struct reaper_resource_registry {
    atomic_flag lock;
    size_t capacity;
    size_t max_borrows;
    size_t live_count;
    resource_slot_t *slots;
    resource_borrow_entry_t *borrows;
    void *destroy_context;
    reaper_resource_destroy_fn destroy;
};

static _Atomic uint64_t NEXT_GENERATION = ATOMIC_VAR_INIT(UINT64_C(1));
static _Atomic uint64_t NEXT_LEASE_ID = ATOMIC_VAR_INIT(UINT64_C(1));

static void set_error(reaper_resource_error_t *error, reaper_sys_error_t code) {
    if (error == NULL) return;
    error->code = code;
    error->native_code = 0;
    error->bytes_transferred = 0U;
}

static void registry_lock(reaper_resource_registry_t *registry) {
    while (atomic_flag_test_and_set_explicit(&registry->lock, memory_order_acquire)) {
        /* Critical sections contain table operations only. */
    }
}

static void registry_unlock(reaper_resource_registry_t *registry) {
    atomic_flag_clear_explicit(&registry->lock, memory_order_release);
}

static int next_id(_Atomic uint64_t *counter, uint64_t *out_id) {
    uint64_t current;
    uint64_t next;

    if (counter == NULL || out_id == NULL) return 0;
    current = atomic_load_explicit(counter, memory_order_relaxed);
    for (;;) {
        if (current == 0U) return 0;
        next = current == UINT64_MAX ? 0U : current + 1U;
        if (atomic_compare_exchange_weak_explicit(
                counter, &current, next,
                memory_order_relaxed, memory_order_relaxed)) {
            *out_id = current;
            return 1;
        }
    }
}

static int valid_type(uint32_t type_tag) {
    return type_tag >= (uint32_t)REAPER_RESOURCE_IO_FILE &&
           type_tag <= (uint32_t)REAPER_RESOURCE_IO_FUTURE;
}

static reaper_sys_error_t resolve_slot_locked(
    reaper_resource_registry_t *registry,
    const reaper_handle_t *handle,
    reaper_resource_type_tag_t expected_type,
    uint32_t required_rights,
    resource_slot_t **out_slot,
    size_t *out_index
) {
    size_t index;
    resource_slot_t *slot;

    if (registry == NULL || handle == NULL || out_slot == NULL) {
        return REAPER_SYS_INVALID_ARGUMENT;
    }
    if (handle->generation == 0U || handle->ptr == (uintptr_t)0U ||
        handle->ptr > (uintptr_t)registry->capacity) {
        return REAPER_SYS_STALE_HANDLE;
    }
    if ((required_rights & ~REAPER_RESOURCE_RIGHT_KNOWN_MASK) != 0U) {
        return REAPER_SYS_INVALID_ARGUMENT;
    }

    index = (size_t)(handle->ptr - (uintptr_t)1U);
    slot = &registry->slots[index];
    if (slot->state != RESOURCE_SLOT_OPEN || slot->generation != handle->generation) {
        return REAPER_SYS_STALE_HANDLE;
    }
    if (!valid_type(slot->type_tag) || handle->type_tag != slot->type_tag ||
        (expected_type != (reaper_resource_type_tag_t)0 &&
         (uint32_t)expected_type != slot->type_tag)) {
        return REAPER_SYS_WRONG_RESOURCE_TYPE;
    }
    if ((required_rights & ~slot->rights) != 0U) {
        return REAPER_SYS_PERMISSION_DENIED;
    }

    *out_slot = slot;
    if (out_index != NULL) *out_index = index;
    return REAPER_SYS_OK;
}

reaper_sys_error_t reaper_resource_registry_create(
    const reaper_resource_registry_config_t *config,
    reaper_resource_registry_t **out_registry,
    reaper_resource_error_t *error
) {
    reaper_resource_registry_t *registry;

    set_error(error, REAPER_SYS_INVALID_ARGUMENT);
    if (out_registry == NULL) return REAPER_SYS_INVALID_ARGUMENT;
    *out_registry = NULL;
    if (config == NULL || config->abi_version != REAPER_RESOURCE_RUNTIME_ABI ||
        config->struct_size < (uint32_t)sizeof(*config) ||
        config->capacity == 0U ||
        config->capacity > (size_t)REAPER_RESOURCE_REGISTRY_MAX_CAPACITY ||
        config->capacity > (size_t)UINTPTR_MAX ||
        config->max_borrows == 0U ||
        config->max_borrows > (size_t)REAPER_RESOURCE_REGISTRY_MAX_BORROWS ||
        config->destroy == NULL) {
        return REAPER_SYS_INVALID_ARGUMENT;
    }
    if (config->capacity > SIZE_MAX / sizeof(resource_slot_t) ||
        config->max_borrows > SIZE_MAX / sizeof(resource_borrow_entry_t)) {
        set_error(error, REAPER_SYS_OVERFLOW);
        return REAPER_SYS_OVERFLOW;
    }

    registry = (reaper_resource_registry_t *)calloc(1U, sizeof(*registry));
    if (registry == NULL) {
        set_error(error, REAPER_SYS_OUT_OF_MEMORY);
        return REAPER_SYS_OUT_OF_MEMORY;
    }
    registry->slots = (resource_slot_t *)calloc(config->capacity, sizeof(*registry->slots));
    registry->borrows = (resource_borrow_entry_t *)calloc(config->max_borrows, sizeof(*registry->borrows));
    if (registry->slots == NULL || registry->borrows == NULL) {
        free(registry->borrows);
        free(registry->slots);
        free(registry);
        set_error(error, REAPER_SYS_OUT_OF_MEMORY);
        return REAPER_SYS_OUT_OF_MEMORY;
    }

    atomic_flag_clear_explicit(&registry->lock, memory_order_release);
    registry->capacity = config->capacity;
    registry->max_borrows = config->max_borrows;
    registry->destroy_context = config->destroy_context;
    registry->destroy = config->destroy;
    *out_registry = registry;
    set_error(error, REAPER_SYS_OK);
    return REAPER_SYS_OK;
}

reaper_sys_error_t reaper_resource_registry_destroy(
    reaper_resource_registry_t *registry,
    reaper_resource_error_t *error
) {
    size_t index;
    if (registry == NULL) {
        set_error(error, REAPER_SYS_INVALID_ARGUMENT);
        return REAPER_SYS_INVALID_ARGUMENT;
    }

    registry_lock(registry);
    if (registry->live_count != 0U) {
        registry_unlock(registry);
        set_error(error, REAPER_SYS_BUSY);
        return REAPER_SYS_BUSY;
    }
    for (index = 0U; index < registry->max_borrows; ++index) {
        if (registry->borrows[index].active) {
            registry_unlock(registry);
            set_error(error, REAPER_SYS_BUSY);
            return REAPER_SYS_BUSY;
        }
    }
    registry_unlock(registry);

    free(registry->borrows);
    free(registry->slots);
    memset(registry, 0, sizeof(*registry));
    free(registry);
    set_error(error, REAPER_SYS_OK);
    return REAPER_SYS_OK;
}

reaper_sys_error_t reaper_resource_register(
    reaper_resource_registry_t *registry,
    reaper_resource_type_tag_t type_tag,
    uint32_t rights,
    void *payload,
    reaper_handle_t *out_handle,
    reaper_resource_error_t *error
) {
    size_t index;
    uint64_t generation;
    resource_slot_t *slot = NULL;

    set_error(error, REAPER_SYS_INVALID_ARGUMENT);
    if (registry == NULL || payload == NULL || out_handle == NULL ||
        !valid_type((uint32_t)type_tag) ||
        (rights & ~REAPER_RESOURCE_RIGHT_KNOWN_MASK) != 0U) {
        return REAPER_SYS_INVALID_ARGUMENT;
    }
    memset(out_handle, 0, sizeof(*out_handle));
    registry_lock(registry);
    for (index = 0U; index < registry->capacity; ++index) {
        if (registry->slots[index].state == RESOURCE_SLOT_FREE) {
            slot = &registry->slots[index];
            break;
        }
    }
    if (slot == NULL) {
        registry_unlock(registry);
        set_error(error, REAPER_SYS_BUSY);
        return REAPER_SYS_BUSY;
    }
    if (!next_id(&NEXT_GENERATION, &generation)) {
        registry_unlock(registry);
        set_error(error, REAPER_SYS_OVERFLOW);
        return REAPER_SYS_OVERFLOW;
    }

    slot->generation = generation;
    slot->type_tag = (uint32_t)type_tag;
    slot->rights = rights;
    slot->flags = (uint32_t)REAPER_RESOURCE_HANDLE_OPEN;
    if ((rights & (uint32_t)REAPER_RESOURCE_RIGHT_READ) != 0U)
        slot->flags |= (uint32_t)REAPER_RESOURCE_HANDLE_READABLE;
    if ((rights & (uint32_t)REAPER_RESOURCE_RIGHT_WRITE) != 0U)
        slot->flags |= (uint32_t)REAPER_RESOURCE_HANDLE_WRITABLE;
    slot->borrow_count = 0U;
    slot->exclusive_borrow_count = 0U;
    slot->payload = payload;
    slot->state = RESOURCE_SLOT_OPEN;
    ++registry->live_count;

    out_handle->generation = generation;
    out_handle->ptr = (uintptr_t)(index + 1U);
    out_handle->type_tag = (uint32_t)type_tag;
    out_handle->flags = slot->flags;
    registry_unlock(registry);

    set_error(error, REAPER_SYS_OK);
    return REAPER_SYS_OK;
}

reaper_sys_error_t reaper_resource_handle_check(
    reaper_resource_registry_t *registry,
    const reaper_handle_t *handle,
    reaper_resource_type_tag_t expected_type,
    uint32_t required_rights,
    reaper_resource_error_t *error
) {
    resource_slot_t *slot = NULL;
    reaper_sys_error_t status;
    if (registry == NULL) {
        set_error(error, REAPER_SYS_INVALID_ARGUMENT);
        return REAPER_SYS_INVALID_ARGUMENT;
    }
    registry_lock(registry);
    status = resolve_slot_locked(registry, handle, expected_type, required_rights, &slot, NULL);
    registry_unlock(registry);
    set_error(error, status);
    return status;
}

reaper_sys_error_t reaper_resource_borrow_begin(
    reaper_resource_registry_t *registry,
    const reaper_handle_t *handle,
    reaper_resource_type_tag_t expected_type,
    uint32_t required_rights,
    reaper_resource_borrow_mode_t mode,
    reaper_resource_borrow_t *out_borrow,
    void **out_payload,
    reaper_resource_error_t *error
) {
    size_t index;
    size_t borrow_index;
    uint64_t lease_id;
    resource_slot_t *slot = NULL;
    resource_borrow_entry_t *entry = NULL;
    reaper_sys_error_t status;

    set_error(error, REAPER_SYS_INVALID_ARGUMENT);
    if (registry == NULL || out_borrow == NULL || out_payload == NULL ||
        (mode != REAPER_RESOURCE_BORROW_SHARED && mode != REAPER_RESOURCE_BORROW_EXCLUSIVE)) {
        return REAPER_SYS_INVALID_ARGUMENT;
    }
    memset(out_borrow, 0, sizeof(*out_borrow));
    *out_payload = NULL;

    registry_lock(registry);
    status = resolve_slot_locked(registry, handle, expected_type, required_rights, &slot, &index);
    if (status != REAPER_SYS_OK) {
        registry_unlock(registry);
        set_error(error, status);
        return status;
    }
    if ((mode == REAPER_RESOURCE_BORROW_SHARED && slot->exclusive_borrow_count != 0U) ||
        (mode == REAPER_RESOURCE_BORROW_EXCLUSIVE && slot->borrow_count != 0U)) {
        registry_unlock(registry);
        set_error(error, REAPER_SYS_BORROW_CONFLICT);
        return REAPER_SYS_BORROW_CONFLICT;
    }
    for (borrow_index = 0U; borrow_index < registry->max_borrows; ++borrow_index) {
        if (!registry->borrows[borrow_index].active) {
            entry = &registry->borrows[borrow_index];
            break;
        }
    }
    if (entry == NULL) {
        registry_unlock(registry);
        set_error(error, REAPER_SYS_BUSY);
        return REAPER_SYS_BUSY;
    }
    if (!next_id(&NEXT_LEASE_ID, &lease_id)) {
        registry_unlock(registry);
        set_error(error, REAPER_SYS_OVERFLOW);
        return REAPER_SYS_OVERFLOW;
    }

    entry->lease_id = lease_id;
    entry->generation = slot->generation;
    entry->slot_index = index;
    entry->mode = (uint32_t)mode;
    entry->active = 1;
    ++slot->borrow_count;
    if (mode == REAPER_RESOURCE_BORROW_EXCLUSIVE) ++slot->exclusive_borrow_count;

    out_borrow->lease_id = lease_id;
    out_borrow->generation = slot->generation;
    out_borrow->slot_token = (uintptr_t)(index + 1U);
    out_borrow->mode = (uint32_t)mode;
    out_borrow->reserved = 0U;
    *out_payload = slot->payload;
    registry_unlock(registry);

    set_error(error, REAPER_SYS_OK);
    return REAPER_SYS_OK;
}

reaper_sys_error_t reaper_resource_borrow_end(
    reaper_resource_registry_t *registry,
    reaper_resource_borrow_t *borrow,
    reaper_resource_error_t *error
) {
    size_t index;
    resource_borrow_entry_t *entry = NULL;
    resource_slot_t *slot;
    reaper_sys_error_t status = REAPER_SYS_STALE_HANDLE;

    if (registry == NULL || borrow == NULL || borrow->lease_id == 0U ||
        borrow->generation == 0U || borrow->slot_token == (uintptr_t)0U) {
        set_error(error, REAPER_SYS_INVALID_ARGUMENT);
        return REAPER_SYS_INVALID_ARGUMENT;
    }

    registry_lock(registry);
    for (index = 0U; index < registry->max_borrows; ++index) {
        resource_borrow_entry_t *candidate = &registry->borrows[index];
        if (candidate->active && candidate->lease_id == borrow->lease_id) {
            entry = candidate;
            break;
        }
    }
    if (entry == NULL || entry->generation != borrow->generation ||
        entry->slot_index + 1U != (size_t)borrow->slot_token ||
        entry->mode != borrow->mode || entry->slot_index >= registry->capacity) {
        registry_unlock(registry);
        set_error(error, REAPER_SYS_STALE_HANDLE);
        return REAPER_SYS_STALE_HANDLE;
    }

    slot = &registry->slots[entry->slot_index];
    if (slot->generation != entry->generation || slot->borrow_count == 0U ||
        (entry->mode == (uint32_t)REAPER_RESOURCE_BORROW_EXCLUSIVE &&
         slot->exclusive_borrow_count == 0U)) {
        registry_unlock(registry);
        set_error(error, REAPER_SYS_STALE_HANDLE);
        return REAPER_SYS_STALE_HANDLE;
    }
    --slot->borrow_count;
    if (entry->mode == (uint32_t)REAPER_RESOURCE_BORROW_EXCLUSIVE)
        --slot->exclusive_borrow_count;
    memset(entry, 0, sizeof(*entry));
    memset(borrow, 0, sizeof(*borrow));
    status = REAPER_SYS_OK;
    registry_unlock(registry);

    set_error(error, status);
    return status;
}

reaper_sys_error_t reaper_resource_release(
    reaper_resource_registry_t *registry,
    const reaper_handle_t *handle,
    reaper_resource_error_t *error
) {
    resource_slot_t *slot = NULL;
    size_t index;
    uint32_t type_tag;
    void *payload;
    reaper_sys_error_t status;

    if (registry == NULL || handle == NULL) {
        set_error(error, REAPER_SYS_INVALID_ARGUMENT);
        return REAPER_SYS_INVALID_ARGUMENT;
    }
    registry_lock(registry);
    status = resolve_slot_locked(registry, handle, (reaper_resource_type_tag_t)0, 0U, &slot, &index);
    if (status != REAPER_SYS_OK) {
        registry_unlock(registry);
        set_error(error, status);
        return status;
    }
    if (slot->borrow_count != 0U) {
        registry_unlock(registry);
        set_error(error, REAPER_SYS_BUSY);
        return REAPER_SYS_BUSY;
    }

    slot->state = RESOURCE_SLOT_CLOSING;
    type_tag = slot->type_tag;
    payload = slot->payload;
    registry_unlock(registry);

    registry->destroy(registry->destroy_context, type_tag, payload);

    registry_lock(registry);
    memset(slot, 0, sizeof(*slot));
    if (registry->live_count > 0U) --registry->live_count;
    registry_unlock(registry);
    set_error(error, REAPER_SYS_OK);
    return REAPER_SYS_OK;
}

size_t reaper_resource_registry_live_count(reaper_resource_registry_t *registry) {
    size_t count;
    if (registry == NULL) return 0U;
    registry_lock(registry);
    count = registry->live_count;
    registry_unlock(registry);
    return count;
}
