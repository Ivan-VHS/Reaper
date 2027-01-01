#include "reaper/file_format.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void checks_basic_language_routes(void) {
    const ReaperFileFormatInfo *format =
        reaper_file_format_for_path("src/kernel.c");
    assert(format != NULL);
    assert(strcmp(format->format_id, "c.source") == 0);
    assert(strcmp(format->backend, "native-c17") == 0);
    assert(strcmp(reaper_file_kind_name(format->kind), "source") == 0);

    format = reaper_file_format_for_path("src/math.cpp");
    assert(format != NULL);
    assert(strcmp(format->backend, "native-cxx") == 0);

    format = reaper_file_format_for_path("src/main.rpr");
    assert(format != NULL);
    assert(strcmp(format->backend, "reaper") == 0);

    format = reaper_file_format_for_path("src/localized.ka");
    assert(format != NULL);
    assert(strcmp(format->format_id, "reaper.source-ukrainian") == 0);
    assert(strcmp(format->backend, "reaper") == 0);

    format = reaper_file_format_for_path("src/localized.most");
    assert(format != NULL);
    assert(strcmp(format->format_id, "reaper.source-most-ru") == 0);
    assert(strcmp(format->backend, "reaper-profile") == 0);

    format = reaper_file_format_for_path("src/localized.most-uk");
    assert(format != NULL);
    assert(strcmp(format->format_id, "reaper.source-most-uk") == 0);
    assert(strcmp(format->backend, "reaper-profile") == 0);

    format = reaper_file_format_for_path("math/proof.gdr");
    assert(format != NULL);
    assert(strcmp(format->format_id, "god-ra.source") == 0);
    assert(strcmp(format->backend, "reaper-godra") == 0);

    format = reaper_file_format_for_path("math/proof.gdx");
    assert(format != NULL);
    assert(strcmp(format->format_id, "god-ra.exchange") == 0);
    assert(format->kind == REAPER_FILE_KIND_DATA);
    assert(strcmp(format->backend, "reaper-godra") == 0);

    format = reaper_file_format_for_path("hardware/target.ptl");
    assert(format != NULL);
    assert(strcmp(format->format_id, "pytyliki.source") == 0);
    assert(strcmp(format->backend, "pytyliki-ptl") == 0);

    format = reaper_file_format_for_path("audit/driver.opl");
    assert(format != NULL);
    assert(strcmp(format->format_id, "oplague.source") == 0);
    assert(strcmp(format->backend, "oplague-opl") == 0);
}

static void checks_compound_and_case_sensitive_suffixes(void) {
    const ReaperFileFormatInfo *format =
        reaper_file_format_for_path("types/runtime.d.ts");
    assert(format != NULL);
    assert(strcmp(format->format_id, "typescript.declaration") == 0);

    format = reaper_file_format_for_path("kernel/boot.S");
    assert(format != NULL);
    assert(strcmp(format->backend, "assembler-cpp") == 0);

    format = reaper_file_format_for_path("kernel/boot.s");
    assert(format != NULL);
    assert(strcmp(format->backend, "assembler") == 0);
}

static void checks_special_paths_and_safety_markers(void) {
    const ReaperFileFormatInfo *format =
        reaper_file_format_for_path("build/Taskfile.yml");
    assert(format != NULL);
    assert(strcmp(format->format_id, "taskfile.yaml") == 0);

    format = reaper_file_format_for_path(".env.production");
    assert(format != NULL);
    assert(strcmp(format->format_id, "dotenv.environment") == 0);

    format = reaper_file_format_for_path("tests/api.fixture.json");
    assert(format != NULL);
    assert(format->kind == REAPER_FILE_KIND_TEST_FIXTURE);

    format = reaper_file_format_for_path("secrets/release.key");
    assert(format != NULL);
    assert(reaper_file_format_has_flag(format, REAPER_FILE_FORMAT_SECRET) == 1);
    assert(strcmp(reaper_file_kind_name(format->kind), "secret-material") == 0);

    format = reaper_file_format_for_path("build/app.exe");
    assert(format != NULL);
    assert(reaper_file_format_has_flag(format, REAPER_FILE_FORMAT_BINARY) == 1);

    format = reaper_file_format_for_path("generated/client.pb.go");
    assert(format != NULL);
    assert(reaper_file_format_has_flag(format, REAPER_FILE_FORMAT_GENERATED) == 1);
}

static void checks_conventional_test_paths(void) {
    assert(reaper_file_path_is_test("tests/test_runtime.py") == 1);
    assert(reaper_file_path_is_test("src/runtime.spec.ts") == 1);
    assert(reaper_file_path_is_test("internal/parser_test.go") == 1);
    assert(reaper_file_path_is_test("tests/api.fixture.json") == 1);
    assert(reaper_file_path_is_test("src/runtime.py") == 0);
    assert(reaper_file_path_is_test(NULL) == 0);
}

static void checks_registry_contract(void) {
    assert(reaper_file_format_count() >= 100U);
    assert(reaper_file_format_at(0U) != NULL);
    assert(reaper_file_format_at(reaper_file_format_count()) == NULL);
    assert(reaper_file_format_find_suffix(".rpr") != NULL);
    assert(reaper_file_format_find_suffix(".unknown") == NULL);
    assert(reaper_file_format_for_path(NULL) == NULL);
    assert(reaper_file_format_for_path("") == NULL);
    assert(reaper_file_format_for_path("unknown.extension") == NULL);
    assert(reaper_file_format_for_path("a/") == NULL);
    assert(reaper_file_format_has_flag(NULL, REAPER_FILE_FORMAT_TEXT) == 0);
}

int main(void) {
    checks_basic_language_routes();
    checks_compound_and_case_sensitive_suffixes();
    checks_special_paths_and_safety_markers();
    checks_registry_contract();
    checks_conventional_test_paths();
    puts("native file format registry v1: 5 groups passed");
    return 0;
}
