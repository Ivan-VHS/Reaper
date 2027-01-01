#ifndef VHS_LANGUAGE_GATE_H
#define VHS_LANGUAGE_GATE_H

#include <stdio.h>

int vhs_language_gate_validate(const char *plan_json,
                               const char *github_languages_json,
                               const char *changed_files,
                               const char *expected_repository,
                               FILE *output,
                               FILE *errors);

#endif
