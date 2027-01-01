#ifndef REAPER_ECOSYSTEM_CORE_H
#define REAPER_ECOSYSTEM_CORE_H

#include "reaper/ecosystem_addons.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct rpr_core_subsystem {
    const char *subsystem;
    const char *addon_id;
    const char *source_repo;
    const char *native_target;
} rpr_core_subsystem;

size_t rpr_core_subsystem_count(void);
const rpr_core_subsystem *rpr_core_subsystem_at(size_t index);
int rpr_core_has_subsystem(const char *subsystem);
const char *rpr_core_resolve_target(const char *subsystem);

#ifdef __cplusplus
}
#endif

#endif /* REAPER_ECOSYSTEM_CORE_H */
