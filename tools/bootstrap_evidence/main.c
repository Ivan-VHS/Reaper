#include "reaper/bootstrap_evidence.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
static void usage(void) {
    puts("Reaper Bootstrap Evidence v1 (C17, Python-free)");
    puts("  reaper-bootstrap-evidence sha256 FILE");
    puts("  reaper-bootstrap-evidence compare-c17 STAGE2.c STAGE3.c");
    puts("  reaper-bootstrap-evidence verify-seed SEED EXPECTED_SHA256");
}
int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "sha256") == 0) {
        char digest[65];
        uint64_t bytes = 0u;
        if (!reaper_bootstrap_sha256_file(argv[2], digest, &bytes)) {
            fprintf(stderr, "bootstrap-evidence: cannot hash %s\n", argv[2]);
            return 2;
        }
        printf("%s  %s  (%" PRIu64 " bytes)\n", digest, argv[2], bytes);
        return 0;
    }
    if (argc == 4 && strcmp(argv[1], "compare-c17") == 0) {
        ReaperBootstrapCompareResult result;
        if (!reaper_bootstrap_compare_files(argv[2], argv[3], &result)) {
            fputs("bootstrap-evidence: unable to compare C17 artifacts\n", stderr);
            return 2;
        }
        printf("stage2_sha256=%s\n", result.left_sha256);
        printf("stage3_sha256=%s\n", result.right_sha256);
        printf("stage2_bytes=%" PRIu64 "\n", result.left_bytes);
        printf("stage3_bytes=%" PRIu64 "\n", result.right_bytes);
        if (!result.identical) {
            printf("first_mismatch_offset=%" PRIu64 "\n", result.first_mismatch_offset);
            puts("STAGE2_STAGE3_BYTE_MATCH: FAIL");
            return 1;
        }
        puts("STAGE2_STAGE3_BYTE_MATCH: PASS");
        return 0;
    }
    if (argc == 4 && strcmp(argv[1], "verify-seed") == 0) {
        char actual[65] = {0};
        uint64_t bytes = 0u;
        const int verified = reaper_bootstrap_verify_seed_file(argv[2], argv[3], actual, &bytes);
        if (actual[0] == '\0') {
            fprintf(stderr, "bootstrap-evidence: cannot hash seed %s or digest is malformed\n", argv[2]);
            return 2;
        }
        printf("seed_sha256=%s\n", actual);
        printf("seed_bytes=%" PRIu64 "\n", bytes);
        if (!verified) { puts("SEED_SHA256_VERIFICATION: FAIL"); return 1; }
        puts("SEED_SHA256_VERIFICATION: PASS");
        return 0;
    }
    usage();
    return argc == 2 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) ? 0 : 2;
}
