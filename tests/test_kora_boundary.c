#include "reaper/kora_boundary.h"

#include <assert.h>
#include <string.h>

int main(void) {
    char signature[5] = {0};

    assert(reaper_kora_boundary_signature(
        "hello", 5U, "world", 5U, signature
    ) == REAPER_KORA_OK);
    assert(strcmp(signature, "lowo") == 0);

    assert(reaper_kora_boundary_signature(
        "HELLO", 5U, "WORLD", 5U, signature
    ) == REAPER_KORA_OK);
    assert(strcmp(signature, "lowo") == 0);

    assert(reaper_kora_boundary_signature(
        "a", 1U, "world", 5U, signature
    ) == REAPER_KORA_INVALID_ARGUMENT);
    assert(signature[0] == '\0');

    assert(reaper_kora_boundary_signature(
        "hello", 5U, "мир", strlen("мир"), signature
    ) == REAPER_KORA_UNSUPPORTED_CHARACTER);

    assert(reaper_kora_boundary_signature(
        NULL, 0U, "world", 5U, signature
    ) == REAPER_KORA_INVALID_ARGUMENT);

    assert(reaper_kora_boundary_signature(
        "hello", 5U, "world", 5U, NULL
    ) == REAPER_KORA_INVALID_ARGUMENT);

    return 0;
}
