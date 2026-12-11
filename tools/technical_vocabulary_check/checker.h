#ifndef TECHNICAL_VOCABULARY_CHECKER_H
#define TECHNICAL_VOCABULARY_CHECKER_H
#include <stddef.h>
#include <stdio.h>
typedef struct tv_module_source { const char *path; const char *source; } tv_module_source;
int tv_validate_module_text(const char *source, const char *path, char *module_id, size_t module_id_capacity);
int tv_validate_module_set(const tv_module_source *modules, size_t module_count, size_t expected_count, FILE *output, FILE *errors);
#endif
