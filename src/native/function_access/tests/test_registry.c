#ifdef NDEBUG
#undef NDEBUG
#endif

#include "ivh/function_access.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

int main(void)
{
    size_t count = 0u;
    const fa_item *items = fa_registry_items(&count);
    const fa_item *matches[8];
    char output[1024];

    assert(fa_registry_validate());
    assert(items != NULL);
    assert(count > 0u);
    assert(fa_registry_find(items[0].id) == &items[0]);
    assert(fa_registry_find(NULL) == NULL);
    assert(fa_registry_find("ivh-id-that-does-not-exist") == NULL);
    assert(fa_registry_find_matches("", matches, 8u) == count);
    assert(fa_registry_find_matches("this-string-should-not-match", matches, 8u) == 0u);
    assert(strcmp(fa_status_name(FA_STATUS_C_NATIVE), "c-native") == 0);
    assert(strcmp(fa_route_name(FA_ROUTE_NONE), "none") == 0);
    assert(fa_registry_action_available("native-command-search") == 1);
    assert(fa_registry_action_available("native-expression-check") == 1);
    assert(fa_registry_action_available("ivh-id-that-does-not-exist") == 0);
    assert(fa_registry_execute("ivh-id-that-does-not-exist", "", output,
                               sizeof(output)) == FA_ACTION_NOT_FOUND);
    assert(strstr(output, "Unknown function ID") != NULL);
    assert(fa_registry_execute("native-expression-check", "1 + 2", output,
                               sizeof(output)) == FA_ACTION_OK);
    assert(strstr(output, "AST nodes: 3") != NULL);
    assert(fa_registry_execute("native-expression-check", "1 + * 2", output,
                               sizeof(output)) == FA_ACTION_FAILED);
    assert(fa_registry_execute("native-expression-check", "(12 - 3) * -2", output,
                               sizeof(output)) == FA_ACTION_OK);
    assert(fa_registry_execute("native-command-search", "elf", output,
                               sizeof(output)) == FA_ACTION_OK);
    assert(strstr(output, "toolchain.elf") != NULL);
    return 0;
}
