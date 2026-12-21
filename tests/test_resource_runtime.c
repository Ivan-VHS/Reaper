#include "reaper/resource_runtime.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct test_payload {
    int value;
    int destroyed;
} test_payload_t;

typedef struct destroy_state {
    size_t calls;
    uint32_t last_type;
} destroy_state_t;

static void destroy_payload(void *context, uint32_t type_tag, void *payload) {
    destroy_state_t *state = (destroy_state_t *)context;
    test_payload_t *item = (test_payload_t *)payload;
    assert(state != NULL);
    assert(item != NULL);
    ++state->calls;
    state->last_type = type_tag;
    item->destroyed = 1;
}

static reaper_resource_registry_t *make_registry(
    destroy_state_t *state, size_t capacity, size_t max_borrows
) {
    reaper_resource_registry_config_t config;
    reaper_resource_registry_t *registry = NULL;
    reaper_resource_error_t error;
    memset(&config, 0, sizeof(config));
    config.abi_version = REAPER_RESOURCE_RUNTIME_ABI;
    config.struct_size = (uint32_t)sizeof(config);
    config.capacity = capacity;
    config.max_borrows = max_borrows;
    config.destroy_context = state;
    config.destroy = destroy_payload;
    assert(reaper_resource_registry_create(&config, &registry, &error) == REAPER_SYS_OK);
    assert(error.code == REAPER_SYS_OK);
    assert(registry != NULL);
    return registry;
}

static void test_register_check_release_and_generation(void) {
    destroy_state_t state = {0U, 0U};
    test_payload_t first = {11, 0};
    test_payload_t second = {22, 0};
    reaper_resource_registry_t *registry = make_registry(&state, 1U, 4U);
    reaper_resource_error_t error;
    reaper_handle_t a;
    reaper_handle_t b;

    assert(reaper_resource_register(registry, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_READ | REAPER_RESOURCE_RIGHT_METADATA,
        &first, &a, &error) == REAPER_SYS_OK);
    assert(a.generation != 0U && a.ptr == (uintptr_t)1U);
    assert((a.flags & REAPER_RESOURCE_HANDLE_OPEN) != 0U);
    assert((a.flags & REAPER_RESOURCE_HANDLE_READABLE) != 0U);
    assert((a.flags & REAPER_RESOURCE_HANDLE_WRITABLE) == 0U);
    assert(reaper_resource_handle_check(registry, &a, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_READ, &error) == REAPER_SYS_OK);
    assert(reaper_resource_handle_check(registry, &a, REAPER_RESOURCE_DB_CONN,
        0U, &error) == REAPER_SYS_WRONG_RESOURCE_TYPE);
    assert(reaper_resource_handle_check(registry, &a, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_WRITE, &error) == REAPER_SYS_PERMISSION_DENIED);
    assert(reaper_resource_registry_live_count(registry) == 1U);
    assert(reaper_resource_release(registry, &a, &error) == REAPER_SYS_OK);
    assert(first.destroyed == 1);
    assert(state.calls == 1U && state.last_type == (uint32_t)REAPER_RESOURCE_IO_FILE);
    assert(reaper_resource_handle_check(registry, &a, REAPER_RESOURCE_IO_FILE,
        0U, &error) == REAPER_SYS_STALE_HANDLE);
    assert(reaper_resource_release(registry, &a, &error) == REAPER_SYS_STALE_HANDLE);

    assert(reaper_resource_register(registry, REAPER_RESOURCE_DB_CONN,
        REAPER_RESOURCE_RIGHT_DATABASE, &second, &b, &error) == REAPER_SYS_OK);
    assert(b.ptr == a.ptr);
    assert(b.generation != a.generation);
    assert(reaper_resource_handle_check(registry, &a, REAPER_RESOURCE_IO_FILE,
        0U, &error) == REAPER_SYS_STALE_HANDLE);
    assert(reaper_resource_release(registry, &b, &error) == REAPER_SYS_OK);
    assert(second.destroyed == 1);
    assert(reaper_resource_registry_destroy(registry, &error) == REAPER_SYS_OK);
}

static void test_borrow_exclusion_and_single_use_tokens(void) {
    destroy_state_t state = {0U, 0U};
    test_payload_t payload = {7, 0};
    reaper_resource_registry_t *registry = make_registry(&state, 2U, 4U);
    reaper_resource_error_t error;
    reaper_handle_t handle;
    reaper_resource_borrow_t first;
    reaper_resource_borrow_t copied;
    reaper_resource_borrow_t second;
    void *borrowed = NULL;

    assert(reaper_resource_register(registry, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_READ | REAPER_RESOURCE_RIGHT_WRITE,
        &payload, &handle, &error) == REAPER_SYS_OK);
    assert(reaper_resource_borrow_begin(registry, &handle, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_READ, REAPER_RESOURCE_BORROW_SHARED,
        &first, &borrowed, &error) == REAPER_SYS_OK);
    assert(borrowed == &payload);
    copied = first;
    assert(reaper_resource_borrow_begin(registry, &handle, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_READ, REAPER_RESOURCE_BORROW_SHARED,
        &second, &borrowed, &error) == REAPER_SYS_OK);
    assert(reaper_resource_borrow_begin(registry, &handle, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_WRITE, REAPER_RESOURCE_BORROW_EXCLUSIVE,
        &(reaper_resource_borrow_t){0}, &borrowed, &error) == REAPER_SYS_BORROW_CONFLICT);
    assert(reaper_resource_release(registry, &handle, &error) == REAPER_SYS_BUSY);

    assert(reaper_resource_borrow_end(registry, &first, &error) == REAPER_SYS_OK);
    assert(reaper_resource_borrow_end(registry, &copied, &error) == REAPER_SYS_STALE_HANDLE);
    assert(reaper_resource_borrow_end(registry, &second, &error) == REAPER_SYS_OK);
    assert(reaper_resource_borrow_begin(registry, &handle, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_WRITE, REAPER_RESOURCE_BORROW_EXCLUSIVE,
        &first, &borrowed, &error) == REAPER_SYS_OK);
    assert(reaper_resource_borrow_begin(registry, &handle, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_READ, REAPER_RESOURCE_BORROW_SHARED,
        &second, &borrowed, &error) == REAPER_SYS_BORROW_CONFLICT);
    assert(reaper_resource_borrow_end(registry, &first, &error) == REAPER_SYS_OK);
    assert(reaper_resource_release(registry, &handle, &error) == REAPER_SYS_OK);
    assert(reaper_resource_registry_destroy(registry, &error) == REAPER_SYS_OK);
}

static void test_capacity_registry_isolation_and_invalid_inputs(void) {
    destroy_state_t state_a = {0U, 0U};
    destroy_state_t state_b = {0U, 0U};
    test_payload_t payload_a = {1, 0};
    test_payload_t payload_b = {2, 0};
    reaper_resource_registry_t *a = make_registry(&state_a, 1U, 1U);
    reaper_resource_registry_t *b = make_registry(&state_b, 1U, 1U);
    reaper_resource_error_t error;
    reaper_handle_t handle_a;
    reaper_handle_t handle_b;

    assert(reaper_resource_register(a, REAPER_RESOURCE_MEMORY_REGION,
        REAPER_RESOURCE_RIGHT_MAP, &payload_a, &handle_a, &error) == REAPER_SYS_OK);
    assert(reaper_resource_register(a, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_READ, &payload_b, &handle_b, &error) == REAPER_SYS_BUSY);
    assert(reaper_resource_handle_check(b, &handle_a, REAPER_RESOURCE_MEMORY_REGION,
        REAPER_RESOURCE_RIGHT_MAP, &error) == REAPER_SYS_STALE_HANDLE);
    assert(reaper_resource_register(b, REAPER_RESOURCE_IO_FUTURE,
        REAPER_RESOURCE_RIGHT_CANCEL, &payload_b, &handle_b, &error) == REAPER_SYS_OK);
    assert(handle_b.generation != handle_a.generation);
    assert(reaper_resource_registry_destroy(a, &error) == REAPER_SYS_BUSY);
    assert(reaper_resource_release(a, &handle_a, &error) == REAPER_SYS_OK);
    assert(reaper_resource_release(b, &handle_b, &error) == REAPER_SYS_OK);
    assert(reaper_resource_registry_destroy(a, &error) == REAPER_SYS_OK);
    assert(reaper_resource_registry_destroy(b, &error) == REAPER_SYS_OK);

    assert(reaper_resource_registry_create(NULL, &a, &error) == REAPER_SYS_INVALID_ARGUMENT);
    assert(reaper_resource_registry_create(NULL, NULL, &error) == REAPER_SYS_INVALID_ARGUMENT);
}

int main(void) {
    test_register_check_release_and_generation();
    test_borrow_exclusion_and_single_use_tokens();
    test_capacity_registry_isolation_and_invalid_inputs();
    puts("resource runtime registry: 3 groups passed");
    return 0;
}
