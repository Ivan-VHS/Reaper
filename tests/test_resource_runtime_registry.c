#include "reaper/resource_runtime.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct test_destroy_state {
    size_t destroyed;
    uint32_t last_type;
} test_destroy_state_t;

typedef struct test_payload {
    uint64_t marker;
} test_payload_t;

static void destroy_payload(void *context, uint32_t type_tag, void *payload) {
    test_destroy_state_t *state = (test_destroy_state_t *)context;
    assert(state != NULL);
    assert(payload != NULL);
    ++state->destroyed;
    state->last_type = type_tag;
    free(payload);
}

static test_payload_t *new_payload(uint64_t marker) {
    test_payload_t *payload = (test_payload_t *)malloc(sizeof(*payload));
    assert(payload != NULL);
    payload->marker = marker;
    return payload;
}

static void test_registry_lifecycle_and_rights(void) {
    reaper_resource_registry_t *registry = NULL;
    reaper_resource_error_t error = { REAPER_SYS_OK, 0, 0U };
    test_destroy_state_t destroyed = { 0U, 0U };
    reaper_resource_registry_config_t config = {
        REAPER_RESOURCE_RUNTIME_ABI,
        (uint32_t)sizeof(reaper_resource_registry_config_t),
        8U,
        16U,
        &destroyed,
        destroy_payload
    };
    reaper_handle_t first = { 0U, 0U, 0U, 0U };
    reaper_handle_t forged_flags;
    reaper_handle_t write_only = { 0U, 0U, 0U, 0U };
    reaper_handle_t stale_copy;
    reaper_resource_borrow_t shared_a = { 0U, 0U, 0U, 0U, 0U };
    reaper_resource_borrow_t shared_b = { 0U, 0U, 0U, 0U, 0U };
    reaper_resource_borrow_t exclusive = { 0U, 0U, 0U, 0U, 0U };
    void *borrowed_payload = NULL;
    reaper_sys_error_t status;

    status = reaper_resource_registry_create(&config, &registry, &error);
    assert(status == REAPER_SYS_OK);
    assert(registry != NULL);
    assert(reaper_resource_registry_live_count(registry) == 0U);

    status = reaper_resource_register(
        registry,
        REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_READ | REAPER_RESOURCE_RIGHT_WRITE |
            REAPER_RESOURCE_RIGHT_METADATA,
        new_payload(UINT64_C(0xA55A)),
        &first,
        &error
    );
    assert(status == REAPER_SYS_OK);
    assert(first.generation != 0U && first.ptr != 0U);
    assert(first.type_tag == (uint32_t)REAPER_RESOURCE_IO_FILE);
    assert(reaper_resource_registry_live_count(registry) == 1U);

    /* Rights live in the registry; copied flags are only advisory. */
    forged_flags = first;
    forged_flags.flags = 0U;
    assert(reaper_resource_handle_check(
        registry, &forged_flags, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_READ, &error
    ) == REAPER_SYS_OK);
    assert(reaper_resource_handle_check(
        registry, &first, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_DATABASE, &error
    ) == REAPER_SYS_PERMISSION_DENIED);
    assert(reaper_resource_handle_check(
        registry, &first, REAPER_RESOURCE_DB_CONN,
        REAPER_RESOURCE_RIGHT_READ, &error
    ) == REAPER_SYS_WRONG_RESOURCE_TYPE);

    status = reaper_resource_borrow_begin(
        registry, &first, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_READ, REAPER_RESOURCE_BORROW_SHARED,
        &shared_a, &borrowed_payload, &error
    );
    assert(status == REAPER_SYS_OK);
    assert(borrowed_payload != NULL);
    assert(((test_payload_t *)borrowed_payload)->marker == UINT64_C(0xA55A));

    status = reaper_resource_borrow_begin(
        registry, &first, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_READ, REAPER_RESOURCE_BORROW_SHARED,
        &shared_b, &borrowed_payload, &error
    );
    assert(status == REAPER_SYS_OK);

    status = reaper_resource_borrow_begin(
        registry, &first, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_WRITE, REAPER_RESOURCE_BORROW_EXCLUSIVE,
        &exclusive, &borrowed_payload, &error
    );
    assert(status == REAPER_SYS_BORROW_CONFLICT);

    /* A live lease blocks release even when the handle itself is valid. */
    assert(reaper_resource_release(registry, &first, &error) == REAPER_SYS_BUSY);
    assert(reaper_resource_registry_destroy(registry, &error) == REAPER_SYS_BUSY);

    assert(reaper_resource_borrow_end(registry, &shared_a, &error) == REAPER_SYS_OK);
    assert(reaper_resource_borrow_end(registry, &shared_b, &error) == REAPER_SYS_OK);
    assert(reaper_resource_borrow_end(registry, &shared_a, &error) == REAPER_SYS_INVALID_ARGUMENT);

    status = reaper_resource_borrow_begin(
        registry, &first, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_WRITE, REAPER_RESOURCE_BORROW_EXCLUSIVE,
        &exclusive, &borrowed_payload, &error
    );
    assert(status == REAPER_SYS_OK);
    assert(reaper_resource_borrow_begin(
        registry, &first, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_READ, REAPER_RESOURCE_BORROW_SHARED,
        &shared_a, &borrowed_payload, &error
    ) == REAPER_SYS_BORROW_CONFLICT);
    assert(reaper_resource_borrow_end(registry, &exclusive, &error) == REAPER_SYS_OK);

    stale_copy = first;
    assert(reaper_resource_release(registry, &first, &error) == REAPER_SYS_OK);
    assert(destroyed.destroyed == 1U);
    assert(destroyed.last_type == (uint32_t)REAPER_RESOURCE_IO_FILE);
    assert(reaper_resource_registry_live_count(registry) == 0U);
    assert(reaper_resource_handle_check(
        registry, &stale_copy, REAPER_RESOURCE_IO_FILE, 0U, &error
    ) == REAPER_SYS_STALE_HANDLE);

    /* Reusing the same slot never revives an old copied handle. */
    status = reaper_resource_register(
        registry, REAPER_RESOURCE_IO_FILE, REAPER_RESOURCE_RIGHT_WRITE,
        new_payload(UINT64_C(0x1234)), &write_only, &error
    );
    assert(status == REAPER_SYS_OK);
    assert(write_only.ptr == first.ptr);
    assert(write_only.generation != first.generation);

    /* Forging the advisory READABLE flag must not grant read rights. */
    write_only.flags |= (uint32_t)REAPER_RESOURCE_HANDLE_READABLE;
    assert(reaper_resource_handle_check(
        registry, &write_only, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_READ, &error
    ) == REAPER_SYS_PERMISSION_DENIED);
    assert(reaper_resource_handle_check(
        registry, &write_only, REAPER_RESOURCE_IO_FILE,
        REAPER_RESOURCE_RIGHT_WRITE, &error
    ) == REAPER_SYS_OK);

    assert(reaper_resource_release(registry, &write_only, &error) == REAPER_SYS_OK);
    assert(destroyed.destroyed == 2U);
    assert(reaper_resource_registry_destroy(registry, &error) == REAPER_SYS_OK);
}

int main(void) {
    test_registry_lifecycle_and_rights();
    puts("resource runtime registry lifecycle and rights: PASS");
    return 0;
}
