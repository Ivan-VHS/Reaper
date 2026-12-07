#include "ivh/function_access.h"

#include <ctype.h>
#include <string.h>

static int string_is_present(const char *value)
{
    return value != NULL && value[0] != '\0';
}

static int contains_folded(const char *text, const char *query)
{
    size_t i;
    size_t j;

    if (!string_is_present(query)) {
        return 1;
    }
    if (!string_is_present(text)) {
        return 0;
    }

    for (i = 0u; text[i] != '\0'; ++i) {
        for (j = 0u; query[j] != '\0'; ++j) {
            const unsigned char left = (unsigned char)text[i + j];
            const unsigned char right = (unsigned char)query[j];
            if (left == '\0' ||
                tolower(left) != tolower(right)) {
                break;
            }
        }
        if (query[j] == '\0') {
            return 1;
        }
    }
    return 0;
}

static int item_matches(const fa_item *item, const char *query)
{
    return contains_folded(item->id, query) ||
           contains_folded(item->name, query) ||
           contains_folded(item->area, query) ||
           contains_folded(item->entry_point, query) ||
           contains_folded(item->boundary, query);
}

const fa_item *fa_registry_items(size_t *count)
{
    extern const fa_item fa_project_items[];
    extern const size_t fa_project_item_count;

    if (count != NULL) {
        *count = fa_project_item_count;
    }
    return fa_project_items;
}

const fa_item *fa_registry_find(const char *id)
{
    size_t count;
    size_t index;
    const fa_item *items = fa_registry_items(&count);

    if (!string_is_present(id)) {
        return NULL;
    }
    for (index = 0u; index < count; ++index) {
        if (strcmp(items[index].id, id) == 0) {
            return &items[index];
        }
    }
    return NULL;
}

size_t fa_registry_find_matches(const char *query,
                                const fa_item **output,
                                size_t capacity)
{
    size_t count;
    size_t index;
    size_t matches = 0u;
    const fa_item *items = fa_registry_items(&count);

    for (index = 0u; index < count; ++index) {
        if (item_matches(&items[index], query)) {
            if (output != NULL && matches < capacity) {
                output[matches] = &items[index];
            }
            ++matches;
        }
    }
    return matches;
}

const char *fa_status_name(fa_status status)
{
    switch (status) {
    case FA_STATUS_C_NATIVE: return "c-native";
    case FA_STATUS_HOST_ONLY: return "host-only";
    case FA_STATUS_PARTIAL: return "partial";
    case FA_STATUS_PLANNED: return "planned";
    case FA_STATUS_UNSUPPORTED: return "unsupported";
    default: return "invalid";
    }
}

const char *fa_route_name(fa_route route)
{
    switch (route) {
    case FA_ROUTE_C_API: return "C API";
    case FA_ROUTE_CLI: return "CLI";
    case FA_ROUTE_GUI: return "GUI";
    case FA_ROUTE_DOCUMENTATION: return "docs";
    case FA_ROUTE_NONE: return "none";
    default: return "invalid";
    }
}

int fa_registry_validate(void)
{
    size_t count;
    size_t left;
    size_t right;
    const fa_item *items = fa_registry_items(&count);

    if (items == NULL || count == 0u) {
        return 0;
    }

    for (left = 0u; left < count; ++left) {
        if (!string_is_present(items[left].id) ||
            !string_is_present(items[left].name) ||
            !string_is_present(items[left].area) ||
            !string_is_present(items[left].entry_point) ||
            !string_is_present(items[left].boundary) ||
            items[left].status < FA_STATUS_C_NATIVE ||
            items[left].status > FA_STATUS_UNSUPPORTED ||
            items[left].route < FA_ROUTE_C_API ||
            items[left].route > FA_ROUTE_NONE) {
            return 0;
        }
        for (right = left + 1u; right < count; ++right) {
            if (strcmp(items[left].id, items[right].id) == 0) {
                return 0;
            }
        }
    }
    return 1;
}
