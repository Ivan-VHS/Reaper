#include "reaper/akira_world.h"

#include <stdio.h>
#include <stdlib.h>

#define AKIRA_WORLD_FILE_LIMIT (16u * 1024u * 1024u)

static int read_file(const char *path, unsigned char **out_bytes, size_t *out_length)
{
    FILE *input = fopen(path, "rb");
    if (input == NULL) return 0;
    if (fseek(input, 0L, SEEK_END) != 0) {
        (void)fclose(input);
        return 0;
    }
    const long file_length = ftell(input);
    if (file_length < 0L || (unsigned long)file_length > AKIRA_WORLD_FILE_LIMIT ||
        fseek(input, 0L, SEEK_SET) != 0) {
        (void)fclose(input);
        return 0;
    }
    const size_t length = (size_t)file_length;
    unsigned char *bytes = (unsigned char *)malloc(length == 0u ? 1u : length);
    if (bytes == NULL) {
        (void)fclose(input);
        return 0;
    }
    if (length != 0u && fread(bytes, 1u, length, input) != length) {
        free(bytes);
        (void)fclose(input);
        return 0;
    }
    if (fclose(input) != 0) {
        free(bytes);
        return 0;
    }
    *out_bytes = bytes;
    *out_length = length;
    return 1;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        (void)fprintf(stderr, "usage: reaper-akira-check PATH.json\n");
        return 2;
    }

    unsigned char *json = NULL;
    size_t json_length = 0u;
    if (!read_file(argv[1], &json, &json_length)) {
        (void)fprintf(stderr, "AKIRA-E0001: cannot read input file within the 16 MiB limit\n");
        return 2;
    }

    ReaperAkiraWorld world = {0};
    ReaperAkiraWorldError error = {0};
    if (!reaper_akira_world_load_json(json, json_length, &world, &error)) {
        (void)fprintf(stderr, "AKIRA-E%04u (%s): %s",
                      (unsigned)error.code,
                      reaper_akira_world_error_name(error.code),
                      error.message);
        if (error.line != 0u)
            (void)fprintf(stderr, " at %zu:%zu", error.line, error.column);
        (void)fputc('\n', stderr);
        free(json);
        return 1;
    }

    (void)printf("AKIRA_WORLD_IR:PASS\n");
    (void)printf("sources=%zu continuities=%zu places=%zu factions=%zu\n",
                 world.counts.sources, world.counts.continuities,
                 world.counts.places, world.counts.factions);
    (void)printf("characters=%zu phenomena=%zu events=%zu relationships=%zu themes=%zu\n",
                 world.counts.characters, world.counts.phenomena,
                 world.counts.events, world.counts.relationships,
                 world.counts.themes);

    reaper_akira_world_free(&world);
    free(json);
    return 0;
}
