#include "vhs_language_gate.h"

#include <stdio.h>
#include <stdlib.h>

static char *read_file(const char *path)
{
    FILE *file = fopen(path, "rb");
    char *buffer;
    size_t capacity = 4096U;
    size_t length = 0U;
    int character;
    if (file == NULL) {
        (void)fprintf(stderr, "Cannot open input file: %s\n", path);
        return NULL;
    }
    buffer = (char *)malloc(capacity);
    if (buffer == NULL) {
        (void)fclose(file);
        return NULL;
    }
    while ((character = fgetc(file)) != EOF) {
        if (length + 1U >= capacity) {
            char *larger;
            if (capacity >= 1024U * 1024U) {
                (void)fprintf(stderr, "Input file exceeds 1 MiB: %s\n", path);
                free(buffer);
                (void)fclose(file);
                return NULL;
            }
            capacity *= 2U;
            larger = (char *)realloc(buffer, capacity);
            if (larger == NULL) {
                free(buffer);
                (void)fclose(file);
                return NULL;
            }
            buffer = larger;
        }
        buffer[length++] = (char)character;
    }
    if (ferror(file) != 0) {
        free(buffer);
        (void)fclose(file);
        return NULL;
    }
    buffer[length] = '\0';
    (void)fclose(file);
    return buffer;
}

int main(int argc, char **argv)
{
    char *plan;
    char *languages;
    char *changed;
    int result;
    if (argc != 5) {
        (void)fprintf(stderr,
                      "Usage: %s <task-plan.json> <github-languages.json> <changed-files.txt> <owner/repository>\n",
                      argc > 0 ? argv[0] : "vhs-language-gate");
        return 2;
    }
    plan = read_file(argv[1]);
    languages = read_file(argv[2]);
    changed = read_file(argv[3]);
    if (plan == NULL || languages == NULL || changed == NULL) {
        free(plan);
        free(languages);
        free(changed);
        return 3;
    }
    result = vhs_language_gate_validate(plan, languages, changed, argv[4], stdout, stderr);
    free(plan);
    free(languages);
    free(changed);
    return result;
}
