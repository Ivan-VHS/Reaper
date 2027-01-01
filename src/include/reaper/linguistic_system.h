#ifndef REAPER_LINGUISTIC_SYSTEM_H
#define REAPER_LINGUISTIC_SYSTEM_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_LINGUISTIC_SYSTEM_ABI_VERSION 1u

typedef struct {
    const char *id;
    const char *label;
    const char *category;
    const char *definition;
    const char *broader_id;
    const char *const *aliases;
    size_t alias_count;
} ReaperLinguisticConcept;

/* Read-only static catalogue. Returned pointers remain valid for process lifetime. */
size_t reaper_linguistic_system_count(void);
const ReaperLinguisticConcept *reaper_linguistic_system_at(size_t index);
const ReaperLinguisticConcept *reaper_linguistic_system_find_id(const char *id);

/*
 * Exact label/alias lookup. ASCII letters are case-insensitive; non-ASCII UTF-8
 * bytes are compared exactly. Returns the total number of matches, even when
 * matches is NULL or capacity is smaller. Polysemous aliases may return >1.
 */
size_t reaper_linguistic_system_lookup(
    const char *label,
    const ReaperLinguisticConcept **matches,
    size_t capacity
);

/* Checks identifiers, aliases, parent references and hierarchy cycles. */
int reaper_linguistic_system_validate(void);

#ifdef __cplusplus
}
#endif

#endif
