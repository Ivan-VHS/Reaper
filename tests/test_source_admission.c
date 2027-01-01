#include "reaper/source_admission.h"

#include <stdio.h>
#include <string.h>

#define REQUIRE(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 0; \
    } \
} while (0)

static int expect_format(
    const char *path,
    const char *extension,
    const char *format_id,
    const char *owner,
    ReaperSourceRoute route
)
{
    ReaperSourceAdmissionInfo info;
    REQUIRE(reaper_source_admission_resolve(path, &info) == REAPER_SOURCE_ADMISSION_OK);
    REQUIRE(strcmp(info.extension, extension) == 0);
    REQUIRE(strcmp(info.format_id, format_id) == 0);
    REQUIRE(strcmp(info.owner_repository, owner) == 0);
    REQUIRE(info.route == route);
    REQUIRE(info.requires_reaper_admission == 1u);
    return 1;
}

static int test_required_extensions_are_routed(void)
{
    REQUIRE(expect_format("src/target.ptl", ".ptl", "pytyliki-source-v1", "Pytyliki", REAPER_SOURCE_ROUTE_CONTRACT_VALIDATOR));
    REQUIRE(expect_format("audit.opl", ".opl", "oplague-inspection-v1", "OPlague", REAPER_SOURCE_ROUTE_DELEGATED_READ_ONLY));
    REQUIRE(expect_format("app.ka", ".ka", "reaper-ka-uk", "Reaper", REAPER_SOURCE_ROUTE_REAPER_PROFILE));
    REQUIRE(expect_format("proof.gdr", ".gdr", "god-ra-source", "Reaper", REAPER_SOURCE_ROUTE_STATIC_VALIDATOR));
    REQUIRE(expect_format("proof.gdx", ".gdx", "god-ra-exchange", "Reaper", REAPER_SOURCE_ROUTE_STATIC_VALIDATOR));
    REQUIRE(expect_format("src/main.most", ".most", "reaper-most-ru", "Reaper", REAPER_SOURCE_ROUTE_REAPER_PROFILE));
    REQUIRE(expect_format("src/main.most-uk", ".most-uk", "reaper-most-uk", "Reaper", REAPER_SOURCE_ROUTE_REAPER_PROFILE));
    return 1;
}

static int test_case_and_path_handling(void)
{
    REQUIRE(expect_format("C:\\work\\APP.KA", ".ka", "reaper-ka-uk", "Reaper", REAPER_SOURCE_ROUTE_REAPER_PROFILE));
    REQUIRE(expect_format("folder.with.dot\\scan.OPL", ".opl", "oplague-inspection-v1", "OPlague", REAPER_SOURCE_ROUTE_DELEGATED_READ_ONLY));
    REQUIRE(expect_format("locale.most-uk", ".most-uk", "reaper-most-uk", "Reaper", REAPER_SOURCE_ROUTE_REAPER_PROFILE));
    return 1;
}

static int test_unknown_and_malformed_paths_fail_closed(void)
{
    ReaperSourceAdmissionInfo info;
    REQUIRE(reaper_source_admission_resolve("main.unknown", &info) == REAPER_SOURCE_ADMISSION_UNKNOWN_EXTENSION);
    REQUIRE(reaper_source_admission_resolve("no-extension", &info) == REAPER_SOURCE_ADMISSION_NO_EXTENSION);
    REQUIRE(reaper_source_admission_resolve("folder/", &info) == REAPER_SOURCE_ADMISSION_NO_EXTENSION);
    REQUIRE(reaper_source_admission_resolve(".hidden", &info) == REAPER_SOURCE_ADMISSION_NO_EXTENSION);
    REQUIRE(reaper_source_admission_resolve(NULL, &info) == REAPER_SOURCE_ADMISSION_INVALID_ARGUMENT);
    REQUIRE(reaper_source_admission_resolve("file.rpr", NULL) == REAPER_SOURCE_ADMISSION_INVALID_ARGUMENT);
    return 1;
}

static int test_execution_boundaries_are_explicit(void)
{
    ReaperSourceAdmissionInfo info;
    REQUIRE(reaper_source_admission_resolve("main.rpr", &info) == REAPER_SOURCE_ADMISSION_OK);
    REQUIRE(reaper_source_admission_native_c17_allowed(&info) == 1);
    REQUIRE(reaper_source_admission_resolve("main.ka", &info) == REAPER_SOURCE_ADMISSION_OK);
    REQUIRE(reaper_source_admission_native_c17_allowed(&info) == 0);
    REQUIRE(reaper_source_admission_resolve("main.most", &info) == REAPER_SOURCE_ADMISSION_OK);
    REQUIRE(reaper_source_admission_native_c17_allowed(&info) == 0);
    REQUIRE(reaper_source_admission_resolve("math.gdr", &info) == REAPER_SOURCE_ADMISSION_OK);
    REQUIRE(info.read_only == 1u && info.executable_by_reaper == 0u);
    REQUIRE(reaper_source_admission_native_c17_allowed(&info) == 0);
    REQUIRE(reaper_source_admission_resolve("target.ptl", &info) == REAPER_SOURCE_ADMISSION_OK);
    REQUIRE(info.executable_by_reaper == 0u);
    REQUIRE(reaper_source_admission_native_c17_allowed(&info) == 0);
    REQUIRE(reaper_source_admission_resolve("audit.opl", &info) == REAPER_SOURCE_ADMISSION_OK);
    REQUIRE(info.read_only == 1u && info.executable_by_reaper == 0u);
    REQUIRE(reaper_source_admission_native_c17_allowed(&info) == 0);
    return 1;
}

int main(void)
{
    if (!test_required_extensions_are_routed() ||
        !test_case_and_path_handling() ||
        !test_unknown_and_malformed_paths_fail_closed() ||
        !test_execution_boundaries_are_explicit()) {
        return 1;
    }
    puts("Reaper source admission tests passed");
    return 0;
}
