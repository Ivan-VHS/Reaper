#include "reaper/package_tree.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const ReaperPackageFileDigest files[] = {
        {
            "README.md",
            "a74cd37a09f1e5448ff36545b6456326d30677a982dec9ee346eda3e4bcd82c1"
        },
        {
            "src/main.rpr",
            "1e8234df7fabdf9c2655443d415f5ee5378774d42c253ecabd901142d581d256"
        }
    };
    char output[65] = {0};

    assert(reaper_package_path_is_safe("reaper.package.json"));
    assert(reaper_package_path_is_safe("src/main.rpr"));
    assert(!reaper_package_path_is_safe("../escape.rpr"));
    assert(!reaper_package_path_is_safe("src/../../escape.rpr"));
    assert(!reaper_package_path_is_safe("/absolute.rpr"));
    assert(!reaper_package_path_is_safe("src\\main.rpr"));
    assert(!reaper_package_path_is_safe(".reaper/packages/pkg"));
    assert(!reaper_package_path_is_safe("reaper.lock.json"));

    assert(reaper_package_tree_sha256(files, 2U, output) == REAPER_PACKAGE_TREE_OK);
    assert(strcmp(output,
        "9ddb1c663588a6b2962a4ca3632d2ca139365662d674e293329f89c3a291845c") == 0);

    assert(reaper_package_tree_sha256(files, 0U, output) == REAPER_PACKAGE_TREE_OK);
    assert(strlen(output) == 64U);
    assert(reaper_package_tree_sha256(files, 1U, NULL) == REAPER_PACKAGE_TREE_E_ARGUMENT);
    assert(reaper_package_tree_sha256(NULL, 1U, output) == REAPER_PACKAGE_TREE_E_ARGUMENT);

    {
        const ReaperPackageFileDigest reversed[] = {files[1], files[0]};
        assert(reaper_package_tree_sha256(reversed, 2U, output) == REAPER_PACKAGE_TREE_E_ORDER);
    }
    {
        const ReaperPackageFileDigest invalid[] = {
            {"src/main.rpr", "not-a-sha256-digest"}
        };
        assert(reaper_package_tree_sha256(invalid, 1U, output) == REAPER_PACKAGE_TREE_E_DIGEST);
    }

    puts("Reaper package tree tests passed.");
    return 0;
}
