#include "ivh/function_access.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

int main(void)
{
    size_t count = 0u;
    const fa_item *items = fa_registry_items(&count);
    const fa_item *matches[8];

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
    return 0;
}
