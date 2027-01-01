#ifndef REAPER_KORA_BOUNDARY_H
#define REAPER_KORA_BOUNDARY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ReaperKoraStatus {
    REAPER_KORA_OK = 0,
    REAPER_KORA_INVALID_ARGUMENT = 1,
    REAPER_KORA_UNSUPPORTED_CHARACTER = 2
} ReaperKoraStatus;

/*
 * Build an ASCII fast-path signature from the last two letters of left_word
 * and the first two letters of right_word. The output is four lowercase
 * letters plus a NUL terminator. Unicode handling remains in the Reaper
 * reference implementation; this helper deliberately rejects non-ASCII
 * letters rather than silently changing their meaning.
 */
ReaperKoraStatus reaper_kora_boundary_signature(
    const char *left_word,
    size_t left_length,
    const char *right_word,
    size_t right_length,
    char output[5]
);

#ifdef __cplusplus
}
#endif

#endif
