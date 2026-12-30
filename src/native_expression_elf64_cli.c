#include "reaper/native_expression_elf64.h"
#include "reaper/compiler_ir.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__unix__) || defined(__APPLE__)
#include <sys/stat.h>
#endif

#define REAPER_NATIVE_AOT_SOURCE_MAX (1024u * 1024u)

#if defined(__unix__) || defined(__APPLE__)
static int paths_refer_to_same_file(const char *source_path, const char *output_path) {
    struct stat source_stat;
    struct stat output_stat;
    if (source_path == NULL || output_path == NULL ||
        stat(source_path, &source_stat) != 0 ||
        stat(output_path, &output_stat) != 0) {
        return 0;
    }
    return source_stat.st_dev == output_stat.st_dev &&
           source_stat.st_ino == output_stat.st_ino;
}
#endif

static void print_usage(FILE *stream, const char *program) {
    (void)fprintf(stream,
        "Usage: %s <source.rpr> -o <output.elf>\n"
        "\n"
        "Compile the bounded Reaper i64 expression profile directly to a\n"
        "static Linux x86-64 ELF64 executable.\n"
        "\n"
        "Qualified source: integer literals, unary +/-, binary + - * and parentheses.\n"
        "Target: x86_64-unknown-linux-gnu (System V AMD64).\n"
        "Unsupported source constructs are rejected before an output image is written.\n",
        program);
}

static char *read_source(const char *path, size_t *length) {
    FILE *file = NULL;
    long file_length;
    char *buffer = NULL;

    if (path == NULL || length == NULL) return NULL;
    *length = 0u;
    file = fopen(path, "rb");
    if (file == NULL) return NULL;
    if (fseek(file, 0L, SEEK_END) != 0 ||
        (file_length = ftell(file)) < 0L ||
        (unsigned long)file_length > (unsigned long)REAPER_NATIVE_AOT_SOURCE_MAX ||
        fseek(file, 0L, SEEK_SET) != 0) {
        (void)fclose(file);
        errno = EFBIG;
        return NULL;
    }

    buffer = (char *)malloc((size_t)file_length + 1u);
    if (buffer == NULL) {
        (void)fclose(file);
        return NULL;
    }
    if ((size_t)file_length != 0u &&
        fread(buffer, 1u, (size_t)file_length, file) != (size_t)file_length) {
        free(buffer);
        (void)fclose(file);
        errno = EIO;
        return NULL;
    }
    if (memchr(buffer, '\\0', (size_t)file_length) != NULL) {
        free(buffer);
        (void)fclose(file);
        errno = EINVAL;
        return NULL;
    }
    if (fclose(file) != 0) {
        free(buffer);
        return NULL;
    }
    buffer[(size_t)file_length] = '\0';
    *length = (size_t)file_length;
    return buffer;
}

static int write_executable(const char *path, const ReaperElf64Buffer *image) {
    FILE *file;
    int success = 0;
    if (path == NULL || image == NULL || image->data == NULL || image->size == 0u || image->size > (uint64_t)SIZE_MAX)
        return 0;
    file = fopen(path, "wb");
    if (file == NULL) return 0;
    if (fwrite(image->data, 1u, (size_t)image->size, file) == (size_t)image->size &&
        fflush(file) == 0) {
        success = 1;
    }
    if (fclose(file) != 0) success = 0;
    if (!success) {
        (void)remove(path);
        return 0;
    }
#if defined(__unix__) || defined(__APPLE__)
    if (chmod(path, S_IRUSR | S_IWUSR | S_IXUSR) != 0) {
        (void)remove(path);
        return 0;
    }
#endif
    return 1;
}

int main(int argc, char **argv) {
    const char *source_path;
    const char *output_path;
    char *source = NULL;
    size_t source_length = 0u;
    ReaperElf64Buffer image = {0};
    ReaperNativeExpressionReport report = {0};
    ReaperNativeExpressionError error = {0};
    ReaperNativeExpressionStatus status;
    int exit_code = 1;

    if (argc == 2 && (strcmp(argv[1], "--help") == 0 ||
                      strcmp(argv[1], "-h") == 0)) {
        print_usage(stdout, argv[0]);
        return 0;
    }
    if (argc != 4 || strcmp(argv[2], "-o") != 0) {
        print_usage(stderr, argv[0]);
        return 2;
    }
    source_path = argv[1];
    output_path = argv[3];
    if (strcmp(source_path, output_path) == 0
#if defined(__unix__) || defined(__APPLE__)
        || paths_refer_to_same_file(source_path, output_path)
#endif
    ) {
        (void)fprintf(stderr, "reaper-native-aot: source and output must not refer to the same file\n");
        return 2;
    }

    source = read_source(source_path, &source_length);
    if (source == NULL) {
        (void)fprintf(stderr, "reaper-native-aot: cannot read '%s': %s\n",
                      source_path, strerror(errno));
        goto cleanup;
    }
    if (source_length == 0u) {
        (void)fprintf(stderr, "reaper-native-aot: source file is empty\n");
        goto cleanup;
    }
    if (strlen(source_path) >= REAPER_COMPILER_IR_SOURCE_MAX) {
        (void)fprintf(stderr, "reaper-native-aot: source path exceeds the 127-byte source identity limit\n");
        goto cleanup;
    }

    status = reaper_native_compile_expression_elf64(
        source, source_path, &image, &report, &error);
    if (status != REAPER_NATIVE_EXPRESSION_OK) {
        (void)fprintf(stderr, "%s:%u:%u: %s: %s\n",
                      source_path, error.line, error.column,
                      reaper_native_expression_status_name(status),
                      error.message[0] != '\0' ? error.message : "compilation failed");
        goto cleanup;
    }

    if (!write_executable(output_path, &image)) {
        (void)fprintf(stderr, "reaper-native-aot: cannot write executable '%s': %s\n",
                      output_path, strerror(errno));
        goto cleanup;
    }

    (void)printf("Reaper native AOT: %s -> %s\n", source_path, output_path);
    (void)printf("target: %s\nABI: %s\nformat: %s\n",
                 report.machine_target, report.process_abi, report.object_format);
    (void)printf("machine bytes: %llu\nimage bytes: %llu\n",
                 (unsigned long long)report.machine_code_bytes,
                 (unsigned long long)report.executable_image_bytes);
    exit_code = 0;

cleanup:
    free(source);
    reaper_elf64_buffer_destroy(&image);
    return exit_code;
}
