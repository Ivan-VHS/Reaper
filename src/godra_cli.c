#include "reaper/godra.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_source(const char *path)
{
    FILE *file = fopen(path, "rb");
    long size;
    char *source;
    size_t read_count;

    if (file == NULL) return NULL;
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }
    size = ftell(file);
    if (size < 0 || (unsigned long)size > GODRA_MAX_SOURCE_BYTES ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    source = malloc((size_t)size + 1u);
    if (source == NULL) {
        fclose(file);
        return NULL;
    }
    read_count = fread(source, 1u, (size_t)size, file);
    if (ferror(file) != 0 || read_count != (size_t)size ||
        memchr(source, '\0', read_count) != NULL) {
        free(source);
        fclose(file);
        return NULL;
    }
    source[read_count] = '\0';
    fclose(file);
    return source;
}

int main(int argc, char **argv)
{
    char *source;
    GodRaError error = {{0}, {0}, 0u, 0u};

    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        puts("GodRa 0.1.0 (Reaper native C17 front-end)");
        return 0;
    }
    if (argc != 2) {
        fputs("Usage: reaper-godra FILE.gdr | --version\n", stderr);
        return 2;
    }

    source = read_source(argv[1]);
    if (source == NULL) {
        fprintf(stderr, "reaper-godra: cannot read %s (2 MiB limit)\n", argv[1]);
        return 2;
    }
    if (!godra_check(source, &error)) {
        fprintf(stderr, "%s:%zu:%zu: %s: %s\n",
                argv[1], error.line, error.column, error.code, error.message);
        free(source);
        return 1;
    }

    printf("%s: GodRa syntax valid (propositions are not proven)\n", argv[1]);
    free(source);
    return 0;
}
