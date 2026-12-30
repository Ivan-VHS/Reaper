#include "reaper/native_expression_elf64.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void write_image(const char *name, const ReaperElf64Buffer *image) {
    char path[1024];
    int written = snprintf(path, sizeof path, "%s/%s",
                           REAPER_NATIVE_EXPRESSION_FIXTURE_DIR, name);
    assert(written > 0 && (size_t)written < sizeof path);
    assert(image != NULL && image->data != NULL && image->size > 4096u);
    FILE *file = fopen(path, "wb");
    assert(file != NULL);
    assert(fwrite(image->data, 1u, (size_t)image->size, file) == (size_t)image->size);
    assert(fclose(file) == 0);
}

static void assert_static_elf64(const ReaperElf64Buffer *image) {
    assert(image != NULL && image->data != NULL && image->size > 4096u);
    assert(memcmp(image->data, "\x7f" "ELF", 4u) == 0);
    assert(image->data[4] == 2u);
    assert(image->data[5] == 1u);
    assert(image->data[16] == 2u && image->data[17] == 0u);
    assert(image->data[18] == 62u && image->data[19] == 0u);
    assert(image->data[32] == 64u);
    assert(image->data[56] == 3u);
    assert(image->data[58] == 0u && image->data[60] == 0u);
}

static void compile_case(const char *source, const char *name,
                         const char *fixture, uint32_t expected_ir_nodes) {
    ReaperElf64Buffer image = {0};
    ReaperNativeExpressionReport report = {0};
    ReaperNativeExpressionError error = {0};
    assert(reaper_native_compile_expression_elf64(
        source, name, &image, &report, &error
    ) == REAPER_NATIVE_EXPRESSION_OK);
    assert(error.status == REAPER_NATIVE_EXPRESSION_OK);
    assert(report.version == 1u);
    assert(strcmp(report.source_target, "reaper.expression.i64.v1") == 0);
    assert(strcmp(report.machine_target, "x86_64-unknown-linux-gnu") == 0);
    assert(strcmp(report.process_abi, "sysv-amd64-native-entry-v1") == 0);
    assert(strcmp(report.object_format, "elf64-et-exec") == 0);
    assert(report.source_ir_nodes == expected_ir_nodes);
    assert(report.machine_ir_values > 0u);
    assert(report.machine_code_bytes > 0u);
    assert(report.relocatable_object_bytes > 0u);
    assert(report.executable_image_bytes == image.size);
    assert_static_elf64(&image);
    write_image(fixture, &image);
    reaper_elf64_buffer_destroy(&image);
}

static void test_source_to_executable_images(void) {
    compile_case("20 + 22", "answer.rpr", "answer.elf", 3u);
    compile_case("-(19 + 23) * 2", "negative.rpr", "negative.elf", 6u);
    compile_case("(19 + 23) * 2 - 7", "composed.rpr", "composed.elf", 7u);
    compile_case("9223372036854775807 + 1", "overflow.rpr", "overflow.elf", 3u);
}

static void test_unsupported_source_fails_closed(void) {
    ReaperElf64Buffer image = {0};
    ReaperNativeExpressionError error = {0};
    assert(reaper_native_compile_expression_elf64(
        "20 / 2", "division.rpr", &image, NULL, &error
    ) == REAPER_NATIVE_EXPRESSION_UNSUPPORTED);

    assert(reaper_native_compile_expression_elf64(
        "20 / 2", "division-no-diagnostic.rpr", &image, NULL, NULL
    ) == REAPER_NATIVE_EXPRESSION_UNSUPPORTED);
    assert(error.message[0] != '\0');
    assert(image.data == NULL && image.size == 0u);

    assert(reaper_native_compile_expression_elf64(
        "missing + 1", "unknown.rpr", &image, NULL, &error
    ) == REAPER_NATIVE_EXPRESSION_HIR_ERROR);
    assert(error.line == 1u && error.column > 0u);
    assert(image.data == NULL && image.size == 0u);

    assert(reaper_native_compile_expression_elf64(
        "20 +", "syntax.rpr", &image, NULL, &error
    ) == REAPER_NATIVE_EXPRESSION_PARSER_ERROR);
    assert(image.data == NULL && image.size == 0u);
}

static void test_malformed_source_fails_closed(void) {
    ReaperElf64Buffer image = {0};
    ReaperNativeExpressionError error = {0};
    const ReaperNativeExpressionStatus status =
        reaper_native_compile_expression_elf64(
            "20 @ 2", "malformed.rpr", &image, NULL, &error
        );
    assert(status == REAPER_NATIVE_EXPRESSION_LEXER_ERROR ||
           status == REAPER_NATIVE_EXPRESSION_PARSER_ERROR);
    assert(error.message[0] != '\0');
    assert(image.data == NULL && image.size == 0u);
}

int main(void) {
    test_source_to_executable_images();
    test_unsupported_source_fails_closed();
    test_malformed_source_fails_closed();
    puts("Reaper source-to-ELF64 executable tests passed");
    return 0;
}
