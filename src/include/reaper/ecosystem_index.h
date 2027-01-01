#ifndef REAPER_ECOSYSTEM_INDEX_H
#define REAPER_ECOSYSTEM_INDEX_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Validate normalized, repository-relative paths from an ecosystem inventory. */
int reaper_ecosystem_valid_relative_path(const char *path);

/* Validate the 40-character hexadecimal Git blob object id (SHA-1 format). */
int reaper_ecosystem_valid_git_blob_sha1(const char *sha1);

/* Copy a lower-case extension into output; hidden files without a suffix use "none". */
int reaper_ecosystem_extension(const char *path, char *output, size_t capacity);

#ifdef __cplusplus
}
#endif

#endif