#ifndef IVH_FUNCTION_ACCESS_H
#define IVH_FUNCTION_ACCESS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum fa_status {
    FA_STATUS_C_NATIVE = 0,
    FA_STATUS_HOST_ONLY,
    FA_STATUS_PARTIAL,
    FA_STATUS_PLANNED,
    FA_STATUS_UNSUPPORTED
} fa_status;

typedef enum fa_route {
    FA_ROUTE_C_API = 0,
    FA_ROUTE_CLI,
    FA_ROUTE_GUI,
    FA_ROUTE_DOCUMENTATION,
    FA_ROUTE_NONE
} fa_route;

typedef enum fa_action_result {
    FA_ACTION_OK = 0,
    FA_ACTION_INVALID_ARGUMENT,
    FA_ACTION_NOT_FOUND,
    FA_ACTION_NOT_AVAILABLE,
    FA_ACTION_FAILED,
    FA_ACTION_BUFFER_TOO_SMALL
} fa_action_result;

typedef struct fa_item {
    const char *id;
    const char *name;
    const char *area;
    fa_status status;
    fa_route route;
    const char *entry_point;
    const char *boundary;
} fa_item;

const fa_item *fa_registry_items(size_t *count);
const fa_item *fa_registry_find(const char *id);
size_t fa_registry_find_matches(const char *query,
                                const fa_item **output,
                                size_t capacity);
int fa_registry_validate(void);
const char *fa_status_name(fa_status status);
const char *fa_route_name(fa_route route);

int fa_registry_action_available(const char *id);
fa_action_result fa_registry_execute(const char *id,
                                     const char *request,
                                     char *output,
                                     size_t output_capacity);
const char *fa_action_result_name(fa_action_result result);

#ifdef __cplusplus
}
#endif

#endif
