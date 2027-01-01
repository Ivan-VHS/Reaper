#ifndef REAPER_BOOTSTRAP_EVIDENCE_H
#define REAPER_BOOTSTRAP_EVIDENCE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    char left_sha256[65];
    char right_sha256[65];
    uint64_t left_bytes;
    uint64_t right_bytes;
    uint64_t first_mismatch_offset;
    int identical;
} ReaperBootstrapCompareResult;
int reaper_bootstrap_sha256_file(const char *path, char digest_hex[65], uint64_t *file_bytes);
int reaper_bootstrap_compare_files(const char *left_path, const char *right_path, ReaperBootstrapCompareResult *result);
int reaper_bootstrap_verify_seed_file(const char *seed_path, const char *expected_sha256, char actual_sha256[65], uint64_t *file_bytes);
#ifdef __cplusplus
}
#endif
#endif
