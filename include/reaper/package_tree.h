#ifndef REAPER_PACKAGE_TREE_H
#define REAPER_PACKAGE_TREE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_PACKAGE_TREE_MAX_FILES 65536U
#define REAPER_PACKAGE_TREE_MAX_PATH_BYTES 4096U

typedef enum {
    REAPER_PACKAGE_TREE_OK = 0,
    REAPER_PACKAGE_TREE_E_ARGUMENT = 1,
    REAPER_PACKAGE_TREE_E_LIMIT = 2,
    REAPER_PACKAGE_TREE_E_PATH = 3,
    REAPER_PACKAGE_TREE_E_ORDER = 4,
    REAPER_PACKAGE_TREE_E_DIGEST = 5,
    REAPER_PACKAGE_TREE_E_HASH = 6
} ReaperPackageTreeStatus;

/* Paths and lowercase SHA-256 digests are borrowed, NUL-terminated strings. */
typedef struct {
    const char *path;
    const char *sha256_hex;
} ReaperPackageFileDigest;

/* Accepts canonical portable relative ASCII paths; rejects traversal and reserved paths.
 * The filesystem-owning caller must separately reject symlink components. */
int reaper_package_path_is_safe(const char *path);

/*
 * Hashes a strictly path-sorted package file table using the
 * REAPER-PACKAGE-TREE-V1 domain-separated, length-prefixed encoding.
 * The caller supplies SHA-256 content digests; this function never opens files.
 */
ReaperPackageTreeStatus reaper_package_tree_sha256(
    const ReaperPackageFileDigest *files,
    size_t file_count,
    char output_hex[65]
);

#ifdef __cplusplus
}
#endif

#endif
