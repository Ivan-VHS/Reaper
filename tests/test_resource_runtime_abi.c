#include "reaper/resource_runtime.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static void checks_handle_layout(void) {
    assert(sizeof(((reaper_handle_t *)0)->generation) == sizeof(uint64_t));
    assert(sizeof(((reaper_handle_t *)0)->ptr) == sizeof(uintptr_t));
    assert(offsetof(reaper_handle_t, generation) == 0U);
    assert(offsetof(reaper_handle_t, ptr) == sizeof(uint64_t));
    assert(offsetof(reaper_handle_t, type_tag) == sizeof(uint64_t) + sizeof(uintptr_t));
    assert(offsetof(reaper_handle_t, flags) ==
           sizeof(uint64_t) + sizeof(uintptr_t) + sizeof(uint32_t));
    assert(sizeof(reaper_handle_t) ==
           sizeof(uint64_t) + sizeof(uintptr_t) + 2U * sizeof(uint32_t));
}

static void checks_stable_resource_tags_and_errors(void) {
    assert(REAPER_RESOURCE_IO_FILE == 1);
    assert(REAPER_RESOURCE_DB_CONN == 2);
    assert(REAPER_RESOURCE_DB_STMT == 3);
    assert(REAPER_RESOURCE_MEMORY_REGION == 4);
    assert(REAPER_RESOURCE_IO_FUTURE == 5);
    assert(REAPER_SYS_OK == 0);
    assert(REAPER_SYS_STALE_HANDLE == 8);
    assert(REAPER_SYS_WRONG_RESOURCE_TYPE == 9);
    assert(REAPER_SYS_SCHEMA_MISMATCH == 16);
    assert(REAPER_SYS_TRANSACTION_ABORTED == 25);
}

static void checks_bounded_stream_contract(void) {
    assert(REAPER_RESOURCE_IO_BLOCK_MAX == (size_t)1048576U);
    assert(REAPER_RESOURCE_PATH_MAX_UTF8 == 4096U);
    assert(REAPER_RESOURCE_WINDOWS_MAX_PATH_UTF16 == 260U);
    assert(REAPER_BLOCK_BYTES != REAPER_BLOCK_PCM_S16_LE);
    assert(REAPER_IO_BLOCKING != REAPER_IO_ASYNC);
}

int main(void) {
    checks_handle_layout();
    checks_stable_resource_tags_and_errors();
    checks_bounded_stream_contract();
    puts("resource runtime ABI v1 contract: 3 groups passed");
    return 0;
}
