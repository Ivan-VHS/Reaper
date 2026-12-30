#include "reaper/bootstrap_evidence.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void write_bytes(const char *path, const char *bytes, size_t length) {
    FILE *file = fopen(path, "wb");
    assert(file != NULL);
    assert(fwrite(bytes, 1u, length, file) == length);
    assert(fclose(file) == 0);
}
int main(void) {
    static const char abc[] = "abc";
    static const char expected_abc[] = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    static const char stage_c[] = "#include <stdint.h>\nint main(void) { return 0; }\n";
    static const char changed_c[] = "#include <stdint.h>\nint main(void) { return 1; }\n";
    char digest[65] = {0}, actual_seed[65] = {0};
    uint64_t bytes = 0u;
    ReaperBootstrapCompareResult comparison;
    write_bytes("bootstrap-evidence-abc.bin", abc, sizeof(abc) - 1u);
    assert(reaper_bootstrap_sha256_file("bootstrap-evidence-abc.bin", digest, &bytes));
    assert(strcmp(digest, expected_abc) == 0 && bytes == 3u);
    assert(reaper_bootstrap_verify_seed_file("bootstrap-evidence-abc.bin", expected_abc, actual_seed, &bytes));
    assert(strcmp(actual_seed, expected_abc) == 0);
    assert(!reaper_bootstrap_verify_seed_file("bootstrap-evidence-abc.bin",
        "0000000000000000000000000000000000000000000000000000000000000000", actual_seed, &bytes));
    assert(!reaper_bootstrap_verify_seed_file("bootstrap-evidence-abc.bin", "not-a-sha256", actual_seed, &bytes));
    write_bytes("bootstrap-stage2-fixture.c", stage_c, sizeof(stage_c) - 1u);
    write_bytes("bootstrap-stage3-fixture.c", stage_c, sizeof(stage_c) - 1u);
    assert(reaper_bootstrap_compare_files("bootstrap-stage2-fixture.c", "bootstrap-stage3-fixture.c", &comparison));
    assert(comparison.identical == 1 && comparison.first_mismatch_offset == UINT64_MAX);
    assert(strcmp(comparison.left_sha256, comparison.right_sha256) == 0);
    assert(comparison.left_bytes == sizeof(stage_c) - 1u);
    write_bytes("bootstrap-stage3-fixture.c", changed_c, sizeof(changed_c) - 1u);
    assert(reaper_bootstrap_compare_files("bootstrap-stage2-fixture.c", "bootstrap-stage3-fixture.c", &comparison));
    assert(comparison.identical == 0 && comparison.first_mismatch_offset != UINT64_MAX);
    assert(strcmp(comparison.left_sha256, comparison.right_sha256) != 0);
    remove("bootstrap-evidence-abc.bin");
    remove("bootstrap-stage2-fixture.c");
    remove("bootstrap-stage3-fixture.c");
    puts("native bootstrap evidence tests: PASS");
    return 0;
}
