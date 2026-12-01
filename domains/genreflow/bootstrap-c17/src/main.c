#include "genref.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(FILE *out) {
    fprintf(out,
        "GENREFLOW compiler v0.1.0-alpha\n"
        "Genre-first, deterministic music language\n\n"
        "Usage:\n"
        "  genref check <source.gen>\n"
        "  genref compile <source.gen.> --emit mir\n"
        "  genref compile <source.gen.> --emit midi --out <file.mid>\n"
        "  genref --version\n"
        "Options:\n"
        "  --emit mir|midi   Select the compilation target\n"
        "  --out PATH        Write output to PATH (required for MIDI)\n"
        "  -h, --help        Show this help\n");
}

int main(int argc, char **argv) {
    if (argc < 2) {
        usage(stderr);
        return 2;
    }
    if (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-V") == 0) {
        puts("GENREFLOW 0.1.0-alpha (C17 bootstrap compiler)");
        return 0;
    }
    if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        usage(stdout);
        return 0;
    }

    bool check_only = strcmp(argv[1], "check") == 0;
    bool compile = strcmp(argv[1], "compile") == 0;
    if ((!check_only && !compile) || argc < 3) {
        usage(stderr);
        return 2;
    }
    const char *source_path = argv[2];
    const char *emit = "mir";
    const char *output_path = NULL;
    for (int i = 3; i < argc; ++i) {
        if (strcmp(argv[i], "--emit") == 0 && i + 1 < argc) {
            emit = argv[++i];
        } else if ((strcmp(argv[i], "--out") == 0 || strcmp(argv[i], "-o") == 0) && i + 1 < argc) {
            output_path = argv[++i];
        } else {
            fprintf(stderr, "genref: unknown or incomplete option '%s'\n", argv[i]);
            return 2;
        }
    }

    if (strcmp(emit, "mir") != 0 && strcmp(emit, "midi") != 0) {
        fprintf(stderr, "genref: unsupported target '%s' (expected mir or midi)\n", emit);
        return 2;
    }
    if (check_only && output_path) {
        fprintf(stderr, "genref: check does not accept --out boot \n");
        return 2;
    }
    if (!check_only && strcmp(emit, "midi") == 0 && !output_path) {
        fprintf(stderr, "genref: --out is required for MIDI output\n");
        return 2;
    }

    GfProgram program;
    if (gf_parse_file(source_path, &program) != 0) return 1;
    if (gf_validate(source_path, &program) == 0) return 1;
    if (check_only) return 0;

    GfEventList events;
    if (gf_generate(&program, &events) != 0) {
        fprintf(stderr, "genref: event generation failed (event cap or memory limit reached)\n");
        return 1;
    }

    int result = 0;
    if (strcmp(emit, "mir") == 0) {
        FILE *out = stdout;
        if (output_path) {
            out = fopen(output_path, "wb");
            if (!out) { perror(output_path); gf_events_free(&events); return 1; }
        }
        result = gf_write_mir(out, &program, &events);
        if (output_path && fclose(out) != 0) result = 1;
    } else {
        result = gf_write_midi(output_path, &program, &events);
        if (result == 0) printf("GENREFLOW: wrote %s (%zu musical events)\n", output_path, events.count);
    }
    gf_events_free(&events);
    return result;
}
