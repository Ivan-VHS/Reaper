#include "reaper/godra.h"
#include "reaper/source_admission.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char *read_bytes(const char *path, size_t maximum, size_t *length)
{
    FILE *file;
    long size;
    unsigned char *bytes;
    size_t count;

    *length = 0u;
    file = fopen(path, "rb");
    if (file == NULL) return NULL;
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }
    size = ftell(file);
    if (size < 0 || (unsigned long)size > (unsigned long)maximum ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }

    bytes = malloc((size_t)size + 1u);
    if (bytes == NULL) {
        fclose(file);
        return NULL;
    }
    count = fread(bytes, 1u, (size_t)size, file);
    if (ferror(file) != 0 || count != (size_t)size) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *length = count;
    return bytes;
}

static void print_error(const char *path, const GodRaError *error)
{
    fprintf(stderr, "%s:%zu:%zu: %s: %s\n",
            path, error->line, error->column, error->code, error->message);
}

int main(int argc, char **argv)
{
    unsigned char *bytes;
    size_t length = 0u;
    GodRaError error = {{0}, {0}, 0u, 0u};
    int valid;

    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        puts("GodRa 0.1.0 (Reaper native C17 frontend; GDX/1)");
        return 0;
    }

    if (argc == 3 && strcmp(argv[1], "--check-exchange") == 0) {
        ReaperSourceAdmissionInfo admission;
        if (reaper_source_admission_resolve(argv[2], &admission) != REAPER_SOURCE_ADMISSION_OK ||
            strcmp(admission.format_id, "god-ra-exchange") != 0) {
            fprintf(stderr, "reaper-godra: source admission requires a .gdx exchange file\\n");
            return 2;
        }
        bytes = read_bytes(argv[2],
                           GODRA_MAX_SOURCE_BYTES + GODRA_EXCHANGE_HEADER_BYTES,
                           &length);
        if (bytes == NULL) {
            fprintf(stderr, "reaper-godra: cannot read exchange file %s\n", argv[2]);
            return 2;
        }
        valid = godra_exchange_validate(bytes, length, &error);
        free(bytes);
        if (!valid) {
            print_error(argv[2], &error);
            return 1;
        }
        printf("%s: GodRa GDX/1 exchange valid\n", argv[2]);
        return 0;
    }

    if (argc != 2) {
        fputs("Usage: reaper-godra FILE.gdr | --check-exchange FILE.gdx | --version\n", stderr);
        return 2;
    }

    {
        ReaperSourceAdmissionInfo admission;
        if (reaper_source_admission_resolve(argv[1], &admission) != REAPER_SOURCE_ADMISSION_OK ||
            strcmp(admission.format_id, "god-ra-source") != 0) {
            fprintf(stderr, "reaper-godra: source admission requires a .gdr source file\\n");
            return 2;
        }
    }

    bytes = read_bytes(argv[1], GODRA_MAX_SOURCE_BYTES, &length);
    if (bytes == NULL || memchr(bytes, '\0', length) != NULL) {
        free(bytes);
        fprintf(stderr, "reaper-godra: cannot read source file %s (2 MiB UTF-8 source limit)\n",
                argv[1]);
        return 2;
    }
    bytes[length] = '\0';
    valid = godra_check((const char *)bytes, &error);
    free(bytes);
    if (!valid) {
        print_error(argv[1], &error);
        return 1;
    }

    printf("%s: GodRa syntax valid (proof obligations are not proven)\n", argv[1]);
    return 0;
}
