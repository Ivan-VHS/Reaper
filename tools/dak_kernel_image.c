#include "reaper/dak_kernel_artifact.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_INPUT_FILE_BYTES (64u * 1024u * 1024u)
#define MAX_TOTAL_INPUT_BYTES (512u * 1024u * 1024u)
#define MAX_OUTPUT_PATH 4096u

static void print_usage(FILE *stream) {
    (void)fprintf(stream,
        "Reaper DAK kernel image tool\n"
        "\n"
        "Build a statically linked, DAK-marked ELF64 kernel artifact:\n"
        "  reaper-dak-kernel-image build --entry SYMBOL --output IMAGE [options] OBJECT...\n"
        "\n"
        "Verify an existing DAK ET_EXEC image and its load plan:\n"
        "  reaper-dak-kernel-image verify IMAGE\n"
        "\n"
        "Options:\n"
        "  --base ADDRESS       Image base (default: 0x400000)\n"
        "  --page-size BYTES   Page size (default: 4096)\n"
        "  --entry SYMBOL      Required kernel entry symbol (default: _start)\n"
        "  --output IMAGE      Output ELF image path\n"
        "  --help              Show this help\n"
        "\n"
        "Inputs must be DAK-marked x86-64 ELF64 ET_REL objects with a compatible\n"
        ".note.dak.abi. The output is a validated static artifact, not proof of a\n"
        "successful Limine boot or a running DAK desktop.\n");
}

static int parse_u64(const char *text, uint64_t *value) {
    char *end = NULL;
    unsigned long long parsed;

    if (text == NULL || text[0] == '\0' || value == NULL || text[0] == '-') {
        return 0;
    }
    errno = 0;
    parsed = strtoull(text, &end, 0);
    if (errno != 0 || end == text || *end != '\0') {
        return 0;
    }
    *value = (uint64_t)parsed;
    return 1;
}

static int read_bounded_file(
    const char *path,
    uint64_t maximum,
    ReaperElf64Buffer *buffer
) {
    FILE *stream = NULL;
    long file_size;
    uint8_t *bytes = NULL;
    size_t expected;
    size_t received;

    if (path == NULL || buffer == NULL) {
        return 0;
    }
    buffer->data = NULL;
    buffer->size = 0u;

    stream = fopen(path, "rb");
    if (stream == NULL) {
        (void)fprintf(stderr, "cannot open '%s': %s\n", path, strerror(errno));
        return 0;
    }
    if (fseek(stream, 0L, SEEK_END) != 0 || (file_size = ftell(stream)) < 0L ||
        (uint64_t)file_size == 0u || (uint64_t)file_size > maximum ||
        fseek(stream, 0L, SEEK_SET) != 0) {
        (void)fprintf(stderr, "input '%s' is empty, too large, or not seekable\n", path);
        (void)fclose(stream);
        return 0;
    }

    expected = (size_t)file_size;
    bytes = (uint8_t *)malloc(expected);
    if (bytes == NULL) {
        (void)fprintf(stderr, "cannot allocate %zu bytes for '%s'\n", expected, path);
        (void)fclose(stream);
        return 0;
    }
    received = fread(bytes, 1u, expected, stream);
    if (received != expected || ferror(stream) != 0) {
        (void)fprintf(stderr, "cannot read complete input '%s'\n", path);
        free(bytes);
        (void)fclose(stream);
        return 0;
    }
    if (fclose(stream) != 0) {
        (void)fprintf(stderr, "cannot close input '%s' cleanly\n", path);
        free(bytes);
        return 0;
    }

    buffer->data = bytes;
    buffer->size = (uint64_t)expected;
    return 1;
}

static int write_image_atomically(
    const char *path,
    const ReaperElf64Buffer *image
) {
    char temporary[MAX_OUTPUT_PATH];
    FILE *stream;
    int written;
    int close_status;
    int rename_status;

    if (path == NULL || image == NULL || image->data == NULL ||
        image->size == 0u || strlen(path) > MAX_OUTPUT_PATH - 5u) {
        (void)fprintf(stderr, "output path or image is invalid\n");
        return 0;
    }

    written = snprintf(temporary, sizeof temporary, "%s.tmp", path);
    if (written < 0 || (size_t)written >= sizeof temporary) {
        (void)fprintf(stderr, "temporary output path is too long\n");
        return 0;
    }

    stream = fopen(temporary, "wb");
    if (stream == NULL) {
        (void)fprintf(stderr, "cannot create '%s': %s\n", temporary, strerror(errno));
        return 0;
    }

    if (image->size > (uint64_t)SIZE_MAX ||
        fwrite(image->data, 1u, (size_t)image->size, stream) != (size_t)image->size ||
        fflush(stream) != 0) {
        (void)fprintf(stderr, "cannot write complete kernel image to '%s'\n", temporary);
        (void)fclose(stream);
        (void)remove(temporary);
        return 0;
    }

    close_status = fclose(stream);
    if (close_status != 0) {
        (void)fprintf(stderr, "cannot close '%s' cleanly\n", temporary);
        (void)remove(temporary);
        return 0;
    }

    rename_status = rename(temporary, path);
    if (rename_status != 0) {
        (void)fprintf(stderr, "cannot publish '%s': %s\n", path, strerror(errno));
        (void)remove(temporary);
        return 0;
    }
    return 1;
}

static void destroy_inputs(ReaperElf64Buffer *objects, uint32_t count) {
    if (objects == NULL) {
        return;
    }
    for (uint32_t i = 0u; i < count; ++i) {
        reaper_elf64_buffer_destroy(&objects[i]);
    }
    free(objects);
}

static int verify_command(const char *path) {
    ReaperElf64Buffer image = {0};
    ReaperElf64Error error = {0};
    uint64_t entry = 0u;
    uint32_t segment_count = 0u;
    ReaperElf64Status status;

    if (!read_bounded_file(path, MAX_TOTAL_INPUT_BYTES, &image)) {
        return 1;
    }
    status = reaper_dak_kernel_image_verify(
        &image, &entry, &segment_count, &error
    );
    if (status != REAPER_ELF64_OK) {
        (void)fprintf(stderr, "DAK image rejected (%s): %s\n",
                      reaper_elf64_status_name(status), error.message);
        reaper_elf64_buffer_destroy(&image);
        return 1;
    }

    (void)printf("DAK ELF64 ET_EXEC verified: entry=0x%016" PRIx64
                 ", PT_LOAD=%" PRIu32 ", bytes=%" PRIu64 "\n",
                 entry, segment_count, image.size);
    reaper_elf64_buffer_destroy(&image);
    return 0;
}

static int build_command(int argc, char **argv) {
    const char *entry_symbol = "_start";
    const char *output_path = NULL;
    uint64_t image_base = 0x400000u;
    uint64_t page_size = 4096u;
    const char *object_paths[REAPER_DAK_KERNEL_IMAGE_MAX_OBJECTS];
    ReaperElf64Buffer *objects = NULL;
    ReaperDakKernelImage image = {0};
    ReaperDakKernelImageInput input;
    ReaperElf64Error error = {0};
    uint32_t object_count = 0u;
    uint64_t total_input_bytes = 0u;
    ReaperElf64Status status;
    int result = 1;

    for (int index = 2; index < argc; ++index) {
        if (strcmp(argv[index], "--entry") == 0 ||
            strcmp(argv[index], "--output") == 0 ||
            strcmp(argv[index], "--base") == 0 ||
            strcmp(argv[index], "--page-size") == 0) {
            const char *option = argv[index];
            if (index + 1 >= argc) {
                (void)fprintf(stderr, "option '%s' requires a value\n", option);
                return 2;
            }
            const char *value = argv[++index];
            if (strcmp(option, "--entry") == 0) {
                if (value[0] == '\0') {
                    (void)fprintf(stderr, "entry symbol cannot be empty\n");
                    return 2;
                }
                entry_symbol = value;
            } else if (strcmp(option, "--output") == 0) {
                output_path = value;
            } else if (strcmp(option, "--base") == 0) {
                if (!parse_u64(value, &image_base)) {
                    (void)fprintf(stderr, "invalid image base '%s'\n", value);
                    return 2;
                }
            } else if (!parse_u64(value, &page_size)) {
                (void)fprintf(stderr, "invalid page size '%s'\n", value);
                return 2;
            }
            continue;
        }
        if (strcmp(argv[index], "--help") == 0) {
            print_usage(stdout);
            return 0;
        }
        if (argv[index][0] == '-') {
            (void)fprintf(stderr, "unknown option '%s'\n", argv[index]);
            return 2;
        }
        if (object_count >= REAPER_DAK_KERNEL_IMAGE_MAX_OBJECTS) {
            (void)fprintf(stderr, "too many input objects (maximum %u)\n",
                          REAPER_DAK_KERNEL_IMAGE_MAX_OBJECTS);
            return 2;
        }
        object_paths[object_count++] = argv[index];
    }

    if (output_path == NULL || output_path[0] == '\0' || object_count == 0u) {
        (void)fprintf(stderr, "build requires --output and at least one ET_REL object\n");
        print_usage(stderr);
        return 2;
    }

    objects = (ReaperElf64Buffer *)calloc(object_count, sizeof *objects);
    if (objects == NULL) {
        (void)fprintf(stderr, "cannot allocate object table\n");
        return 1;
    }

    for (uint32_t i = 0u; i < object_count; ++i) {
        if (!read_bounded_file(object_paths[i], MAX_INPUT_FILE_BYTES, &objects[i])) {
            goto done;
        }
        if (objects[i].size > MAX_TOTAL_INPUT_BYTES - total_input_bytes) {
            (void)fprintf(stderr, "input object set exceeds the total 512 MiB limit\n");
            goto done;
        }
        total_input_bytes += objects[i].size;
    }

    input.objects = objects;
    input.object_count = object_count;
    input.entry_symbol = entry_symbol;
    input.image_base = image_base;
    input.page_size = page_size;
    status = reaper_dak_kernel_image_build(&input, &image, &error);
    if (status != REAPER_ELF64_OK) {
        (void)fprintf(stderr, "DAK image build rejected (%s, item=%" PRIu32 "): %s\n",
                      reaper_elf64_status_name(status), error.item_index,
                      error.message);
        goto done;
    }

    if (!write_image_atomically(output_path, &image.image)) {
        goto done;
    }

    (void)printf("DAK kernel artifact created: %s\n"
                 "  entry: 0x%016" PRIx64 "\n"
                 "  load segments: %" PRIu32 "\n"
                 "  ABI: %" PRIu32 ".%" PRIu32 "\n"
                 "  image bytes: %" PRIu64 "\n"
                 "  state: static ET_EXEC; load plan verified, not boot-tested\n",
                 output_path, image.entry_address, image.load_segment_count,
                 image.abi_major, image.abi_minor, image.image.size);
    result = 0;

done:
    reaper_dak_kernel_image_destroy(&image);
    destroy_inputs(objects, object_count);
    return result;
}

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        print_usage(stdout);
        return 0;
    }
    if (argc >= 2 && strcmp(argv[1], "verify") == 0) {
        if (argc != 3) {
            (void)fprintf(stderr, "verify expects exactly one image path\n");
            print_usage(stderr);
            return 2;
        }
        return verify_command(argv[2]);
    }
    if (argc >= 2 && strcmp(argv[1], "build") == 0) {
        return build_command(argc, argv);
    }

    print_usage(stderr);
    return 2;
}
