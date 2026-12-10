#include "reaper/file_composition.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_LIMIT (4u * 1024u * 1024u)
#define OUTPUT_LIMIT (32u * 1024u * 1024u)

typedef struct {
    char *path;
    char *bytes;
    size_t length;
    char module_id[REAPER_NEURAL_MODULE_ID_MAX];
    const char *atom;
    char dependencies[16][REAPER_NEURAL_MODULE_ID_MAX];
    const char *dependency_refs[16];
    size_t dependency_count;
} OwnedModule;

static void usage(FILE *stream) {
    fprintf(stream,
        "Reaper source-extension composer v1\n"
        "Usage:\n"
        "  reaper-compose classify <source.rpr>\n"
        "  reaper-compose tag <source.rpr>\n"
        "  reaper-compose compose <output.neka.rpr> <module.ne.rpr|module.ka.rpr|module.cp.rpr>...\n"
        "\n"
        "Module metadata is read from leading comments:\n"
        "  # reaper-module: module_id\n"
        "  # reaper-depends: base_module,other_module\n"
        "Untagged neural source is classified as .ne by content.\n");
}

static char *read_source(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    long size;
    char *buffer;
    if (file == NULL || fseek(file, 0, SEEK_END) != 0) {
        if (file != NULL) fclose(file);
        return NULL;
    }
    size = ftell(file);
    if (size <= 0 || (unsigned long)size > INPUT_LIMIT || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    buffer = (char *)malloc((size_t)size + 1u);
    if (buffer == NULL) { fclose(file); return NULL; }
    if (fread(buffer, 1u, (size_t)size, file) != (size_t)size || ferror(file)) {
        free(buffer); fclose(file); return NULL;
    }
    fclose(file);
    buffer[(size_t)size] = '\0';
    *length = (size_t)size;
    return buffer;
}

static int safe_id_char(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
           (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' || ch == '.';
}

static void derive_module_metadata(OwnedModule *module) {
    const char *base = strrchr(module->path, '/');
    const char *windows_base = strrchr(module->path, '\\');
    const char *cursor;
    const char *end;
    size_t id_length;
    if (windows_base != NULL && (base == NULL || windows_base > base)) base = windows_base;
    base = base == NULL ? module->path : base + 1;
    end = strstr(base, ".");
    id_length = end == NULL ? strlen(base) : (size_t)(end - base);
    if (id_length == 0u || id_length >= sizeof module->module_id) id_length = 0u;
    if (id_length > 0u) {
        size_t i;
        for (i = 0u; i < id_length; ++i) if (!safe_id_char(base[i])) id_length = 0u;
    }
    if (id_length == 0u) (void)snprintf(module->module_id, sizeof module->module_id, "module_%lu", (unsigned long)strlen(module->path));
    else { memcpy(module->module_id, base, id_length); module->module_id[id_length] = '\0'; }

    module->dependency_count = 0u;
    cursor = module->bytes;
    while (cursor < module->bytes + module->length) {
        const char *line_end = strchr(cursor, '\n');
        size_t line_length = line_end == NULL ? (size_t)((module->bytes + module->length) - cursor) : (size_t)(line_end - cursor);
        const char *value = NULL;
        if (line_length >= 16u && memcmp(cursor, "# reaper-module:", 16u) == 0) {
            value = cursor + 16u;
            while ((size_t)(value - cursor) < line_length && (*value == ' ' || *value == '\t')) ++value;
            if ((size_t)((line_end == NULL ? module->bytes + module->length : line_end) - value) > 0u) {
                size_t n = (size_t)((line_end == NULL ? module->bytes + module->length : line_end) - value);
                while (n > 0u && (value[n - 1u] == ' ' || value[n - 1u] == '\t' || value[n - 1u] == '\r')) --n;
                if (n < sizeof module->module_id) { memcpy(module->module_id, value, n); module->module_id[n] = '\0'; }
            }
        } else if (line_length >= 17u && memcmp(cursor, "# reaper-depends:", 17u) == 0) {
            value = cursor + 17u;
            while ((size_t)(value - cursor) < line_length && (*value == ' ' || *value == '\t')) ++value;
            while ((size_t)(value - cursor) < line_length && module->dependency_count < 16u) {
                const char *comma = memchr(value, ',', (size_t)((line_end == NULL ? module->bytes + module->length : line_end) - value));
                const char *limit = comma == NULL ? (line_end == NULL ? module->bytes + module->length : line_end) : comma;
                size_t n = (size_t)(limit - value);
                while (n > 0u && (value[n - 1u] == ' ' || value[n - 1u] == '\t' || value[n - 1u] == '\r')) --n;
                while (n > 0u && (*value == ' ' || *value == '\t')) { ++value; --n; }
                if (n > 0u && n < REAPER_NEURAL_MODULE_ID_MAX) {
                    memcpy(module->dependencies[module->dependency_count], value, n);
                    module->dependencies[module->dependency_count][n] = '\0';
                    module->dependency_refs[module->dependency_count] = module->dependencies[module->dependency_count];
                    ++module->dependency_count;
                }
                if (comma == NULL) break;
                value = comma + 1;
            }
        } else if (line_length > 0u && cursor[0] != '#' && cursor[0] != ' ' && cursor[0] != '\t') {
            break;
        }
        cursor = line_end == NULL ? module->bytes + module->length : line_end + 1;
    }
}

static int write_output(const char *path, const char *bytes, size_t length) {
    FILE *file = fopen(path, "wb");
    int ok;
    if (file == NULL) return 0;
    ok = fwrite(bytes, 1u, length, file) == length && fflush(file) == 0;
    if (fclose(file) != 0) ok = 0;
    return ok;
}

static int command_classify(const char *path) {
    size_t length = 0u;
    char *source = read_source(path, &length);
    unsigned confidence = 0u;
    ReaperSourceKind kind;
    char compound[REAPER_FILE_EXTENSION_MAX_BYTES];
    char language[16];
    ReaperComposeError error;
    if (source == NULL) { fprintf(stderr, "reaper-compose: cannot read source file\n"); return 2; }
    kind = reaper_source_classify(source, length, &confidence);
    if (kind == REAPER_SOURCE_OTHER) {
        printf("kind=other confidence=%u extension=.rpr\n", confidence);
    } else {
        const char *atom = reaper_source_kind_atom(kind);
        printf("kind=%s confidence=%u extension=.%s.rpr\n",
               kind == REAPER_SOURCE_NEURAL ? "neural" :
               kind == REAPER_SOURCE_KNOWLEDGE_ADAPTER ? "knowledge-adapter" : "composition-profile",
               confidence, atom);
    }
    (void)reaper_file_extension_parse(path, compound, sizeof compound,
                                      language, sizeof language, &error);
    free(source);
    return 0;
}

static int command_tag(const char *path) {
    size_t source_length = 0u;
    char *source = read_source(path, &source_length);
    char compound[REAPER_FILE_EXTENSION_MAX_BYTES];
    char language[16];
    const char *filename_start = path;
    const char *slash;
    const char *backslash;
    const char *last_dot;
    const char *atom;
    char *destination;
    size_t prefix_length, path_length, destination_capacity;
    ReaperComposeError error;
    ReaperComposeStatus status;
    ReaperSourceKind kind;
    if (source == NULL) {
        fprintf(stderr, "reaper-compose: cannot read source file\n");
        return 2;
    }
    status = reaper_file_extension_parse(path, compound, sizeof compound,
                                         language, sizeof language, &error);
    if (status != REAPER_COMPOSE_OK || strcmp(language, "rpr") != 0 || compound[0] != '\0') {
        fprintf(stderr, "reaper-compose: tag accepts only an untagged .rpr source file\n");
        free(source);
        return 2;
    }
    kind = reaper_source_classify(source, source_length, NULL);
    atom = reaper_source_kind_atom(kind);
    if (atom == NULL) {
        fprintf(stderr, "reaper-compose: source is not confidently classifiable as ne, ka or cp\n");
        free(source);
        return 1;
    }
    slash = strrchr(path, '/');
    backslash = strrchr(path, '\\');
    if (slash != NULL && slash + 1u > filename_start) filename_start = slash + 1u;
    if (backslash != NULL && backslash + 1u > filename_start) filename_start = backslash + 1u;
    last_dot = strrchr(filename_start, '.');
    if (last_dot == NULL) {
        fprintf(stderr, "reaper-compose: source filename has no .rpr suffix\n");
        free(source);
        return 2;
    }
    path_length = strlen(path);
    prefix_length = (size_t)(last_dot - path);
    if (path_length > SIZE_MAX - 8u) {
        free(source);
        return 1;
    }
    destination_capacity = prefix_length + 1u + 2u + 4u + 1u;
    destination = (char *)malloc(destination_capacity);
    if (destination == NULL) {
        free(source);
        return 1;
    }
    memcpy(destination, path, prefix_length);
    destination[prefix_length] = '.';
    memcpy(destination + prefix_length + 1u, atom, 2u);
    memcpy(destination + prefix_length + 3u, ".rpr", 4u);
    destination[prefix_length + 7u] = '\0';
    {
        FILE *existing = fopen(destination, "rb");
        if (existing != NULL) {
            fclose(existing);
            fprintf(stderr, "reaper-compose: destination already exists: %s\n", destination);
            free(destination);
            free(source);
            return 1;
        }
    }
    free(source);
    if (rename(path, destination) != 0) {
        fprintf(stderr, "reaper-compose: unable to rename %s to %s\n", path, destination);
        free(destination);
        return 1;
    }
    printf("tagged=%s kind=%s extension=.%s.rpr\n", destination,
           kind == REAPER_SOURCE_NEURAL ? "neural" :
           kind == REAPER_SOURCE_KNOWLEDGE_ADAPTER ? "knowledge-adapter" : "composition-profile",
           atom);
    free(destination);
    return 0;
}

static int command_compose(int argc, char **argv) {
    const char *output_path = argv[2];
    size_t count = (size_t)(argc - 3);
    OwnedModule *owned;
    ReaperNeuralSource *sources;
    char *combined;
    char extension[REAPER_FILE_EXTENSION_MAX_BYTES];
    char language[16];
    char compound[REAPER_FILE_EXTENSION_MAX_BYTES];
    size_t output_bytes = 0u, i;
    ReaperComposeError error;
    ReaperComposeStatus status;
    if (count == 0u || count > REAPER_NEURAL_MODULE_MAX_COUNT) {
        fprintf(stderr, "reaper-compose: provide 1..%u source modules\n", REAPER_NEURAL_MODULE_MAX_COUNT);
        return 2;
    }
    status = reaper_file_extension_parse(output_path, compound, sizeof compound,
                                         language, sizeof language, &error);
    if (status != REAPER_COMPOSE_OK || strcmp(language, "rpr") != 0 || compound[0] == '\0') {
        fprintf(stderr, "reaper-compose: output must use a registered compound .rpr suffix (for example code.neka.rpr)\n");
        return 2;
    }
    owned = (OwnedModule *)calloc(count, sizeof *owned);
    sources = (ReaperNeuralSource *)calloc(count, sizeof *sources);
    combined = (char *)malloc(OUTPUT_LIMIT);
    if (owned == NULL || sources == NULL || combined == NULL) {
        free(owned); free(sources); free(combined);
        fprintf(stderr, "reaper-compose: unable to allocate bounded composition workspace\n");
        return 1;
    }
    for (i = 0u; i < count; ++i) {
        char source_compound[REAPER_FILE_EXTENSION_MAX_BYTES];
        char source_language[16];
        owned[i].path = argv[i + 3u];
        owned[i].bytes = read_source(owned[i].path, &owned[i].length);
        if (owned[i].bytes == NULL) {
            fprintf(stderr, "reaper-compose: cannot read %s (or file exceeds %u bytes)\n", owned[i].path, INPUT_LIMIT);
            count = i;
            goto fail;
        }
        derive_module_metadata(&owned[i]);
        status = reaper_file_extension_parse(owned[i].path, source_compound,
                    sizeof source_compound, source_language, sizeof source_language, &error);
        if (status != REAPER_COMPOSE_OK || strcmp(source_language, "rpr") != 0) {
            fprintf(stderr, "reaper-compose: %s is not a .rpr source file\n", owned[i].path);
            count = i + 1u; goto fail;
        }
        if (source_compound[0] != '\0') {
            /* Inputs are atomic fragments. A previously composed file must not
             * be flattened into its first atom and silently lose its type set. */
            char first_atom[3] = {source_compound[0], source_compound[1], '\0'};
            if (strlen(source_compound) != 2u) {
                fprintf(stderr, "reaper-compose: %s is already composite; provide its original atomic source fragments\n", owned[i].path);
                count = i + 1u; goto fail;
            }
            if (strcmp(first_atom, "ne") == 0) owned[i].atom = "ne";
            else if (strcmp(first_atom, "ka") == 0) owned[i].atom = "ka";
            else if (strcmp(first_atom, "cp") == 0) owned[i].atom = "cp";
            else { fprintf(stderr, "reaper-compose: unsupported source suffix in %s\n", owned[i].path); count = i + 1u; goto fail; }
        } else {
            const ReaperSourceKind kind = reaper_source_classify(owned[i].bytes, owned[i].length, NULL);
            owned[i].atom = reaper_source_kind_atom(kind);
        }
        if (owned[i].atom == NULL) {
            fprintf(stderr, "reaper-compose: %s has no neural/knowledge/composition signature\n", owned[i].path);
            count = i + 1u; goto fail;
        }
        sources[i].module_id = owned[i].module_id;
        sources[i].extension_atom = owned[i].atom;
        sources[i].source = owned[i].bytes;
        sources[i].source_bytes = owned[i].length;
        sources[i].depends_on = owned[i].dependency_refs;
        sources[i].dependency_count = owned[i].dependency_count;
    }
    status = reaper_neural_compose(sources, count, combined, OUTPUT_LIMIT,
        &output_bytes, extension, sizeof extension, &error);
    if (status != REAPER_COMPOSE_OK) {
        fprintf(stderr, "reaper-compose: %s: %s (item %zu)\n",
                reaper_compose_status_name(status), error.message, error.item_index);
        goto fail;
    }
    if (strcmp(extension, compound) != 0) {
        fprintf(stderr, "reaper-compose: output suffix .%s does not match inputs .%s\n", compound, extension);
        goto fail;
    }
    if (!write_output(output_path, combined, output_bytes)) {
        fprintf(stderr, "reaper-compose: cannot write %s\n", output_path);
        goto fail;
    }
    printf("composed=%zu bytes=%zu extension=.%s.rpr output=%s\n",
           count, output_bytes, extension, output_path);
    for (i = 0u; i < count; ++i) free(owned[i].bytes);
    free(owned); free(sources); free(combined);
    return 0;
fail:
    for (i = 0u; i < count; ++i) free(owned[i].bytes);
    free(owned); free(sources); free(combined);
    return 1;
}

int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "classify") == 0) return command_classify(argv[2]);
    if (argc == 3 && strcmp(argv[1], "tag") == 0) return command_tag(argv[2]);
    if (argc >= 4 && strcmp(argv[1], "compose") == 0) return command_compose(argc, argv);
    usage(argc > 1 ? stderr : stdout);
    return argc > 1 ? 2 : 0;
}
