#ifndef REAPER_ECOSYSTEM_ADDONS_H
#define REAPER_ECOSYSTEM_ADDONS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct rpr_ecosystem_addon {
    const char *id;
    const char *source_repo;
    const char *layer;
    const char *native_target;
    const char *addon_path;
} rpr_ecosystem_addon;

size_t rpr_ecosystem_addon_count(void);
const rpr_ecosystem_addon *rpr_ecosystem_addon_at(size_t index);
const rpr_ecosystem_addon *rpr_ecosystem_addon_find(const char *id);

#ifdef __cplusplus
}
#endif

#endif /* REAPER_ECOSYSTEM_ADDONS_H */
