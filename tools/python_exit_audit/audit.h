#ifndef REAPER_PYTHON_EXIT_AUDIT_H
#define REAPER_PYTHON_EXIT_AUDIT_H

#ifdef __cplusplus
extern "C" {
#endif

enum ReaperPythonExitFlag {
    REAPER_PY_EXIT_SOURCE = 1u << 0,
    REAPER_PY_EXIT_METADATA = 1u << 1,
    REAPER_PY_EXIT_CI = 1u << 2,
    REAPER_PY_EXIT_BUILD = 1u << 3,
    REAPER_PY_EXIT_BUNDLE = 1u << 4
};

unsigned reaper_python_exit_path_flags(const char *path);
unsigned reaper_python_exit_text_flags(const char *path, const char *text);
int reaper_python_exit_self_test(void);

#ifdef __cplusplus
}
#endif

#endif
