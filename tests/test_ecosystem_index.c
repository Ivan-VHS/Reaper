#include "reaper/ecosystem_index.h"

#include <assert.h>
#include <string.h>

int main(void) {
    char extension[32];

    assert(reaper_ecosystem_valid_relative_path("src/main.c"));
    assert(reaper_ecosystem_valid_relative_path("docs/notes.v1.md"));
    assert(!reaper_ecosystem_valid_relative_path("../secret.txt"));
    assert(!reaper_ecosystem_valid_relative_path("src/../secret.txt"));
    assert(!reaper_ecosystem_valid_relative_path("/absolute/path"));
    assert(!reaper_ecosystem_valid_relative_path("src\\main.c"));
    assert(!reaper_ecosystem_valid_relative_path("src//main.c"));
    assert(!reaper_ecosystem_valid_relative_path("src/"));

    assert(reaper_ecosystem_valid_git_blob_sha1("0123456789abcdef0123456789abcdef01234567"));
    assert(reaper_ecosystem_valid_git_blob_sha1("ABCDEF0123456789ABCDEF0123456789ABCDEF01"));
    assert(!reaper_ecosystem_valid_git_blob_sha1("not-a-git-object"));
    assert(!reaper_ecosystem_valid_git_blob_sha1("0123456789abcdef"));

    assert(reaper_ecosystem_extension("src/Main.C", extension, sizeof extension));
    assert(strcmp(extension, "c") == 0);
    assert(reaper_ecosystem_extension("README", extension, sizeof extension));
    assert(strcmp(extension, "none") == 0);
    assert(reaper_ecosystem_extension(".gitignore", extension, sizeof extension));
    assert(strcmp(extension, "none") == 0);
    assert(reaper_ecosystem_extension(".config/settings.JSON", extension, sizeof extension));
    assert(strcmp(extension, "json") == 0);
    assert(!reaper_ecosystem_extension("src/a.c", extension, 1U));
    return 0;
}