#include "audit.h"
#include <ctype.h>
#include <string.h>

static int ends_ci(const char *s, const char *suffix) {
    size_t a = strlen(s), b = strlen(suffix);
    if (b > a) return 0;
    s += a - b;
    for (size_t i = 0; i < b; ++i)
        if (tolower((unsigned char)s[i]) != tolower((unsigned char)suffix[i])) return 0;
    return 1;
}
static const char *base_name(const char *p) {
    const char *base = p;
    for (; *p; ++p) if (*p == '/' || *p == '\\') base = p + 1;
    return base;
}
static int has_ci(const char *s, const char *needle) {
    size_t n = strlen(needle);
    for (; *s; ++s) {
        size_t i = 0;
        while (i < n && s[i] && tolower((unsigned char)s[i]) == tolower((unsigned char)needle[i])) ++i;
        if (i == n) return 1;
    }
    return 0;
}
static int workflow(const char *p) {
    return strncmp(p, ".github/workflows/", 18) == 0 && (ends_ci(p, ".yml") || ends_ci(p, ".yaml"));
}
static int build_file(const char *p) {
    const char *b = base_name(p);
    return strcmp(b, "CMakeLists.txt") == 0 || strcmp(b, "Makefile") == 0 ||
           ends_ci(p, ".sh") || ends_ci(p, ".ps1") || ends_ci(p, ".bat") ||
           ends_ci(p, ".cmd") || ends_ci(p, ".yml") || ends_ci(p, ".yaml") ||
           ends_ci(p, ".toml") || ends_ci(p, ".spec");
}
unsigned reaper_python_exit_path_flags(const char *p) {
    const char *b;
    unsigned f = 0;
    if (!p || !*p) return 0;
    b = base_name(p);
    if (ends_ci(p, ".py") || ends_ci(p, ".pyw") || ends_ci(p, ".pyc") || ends_ci(p, ".pyo")) f |= REAPER_PY_EXIT_SOURCE;
    if (strcmp(b, "pyproject.toml") == 0 || strcmp(b, "setup.py") == 0 ||
        strcmp(b, "setup.cfg") == 0 || strcmp(b, "Pipfile") == 0 ||
        strcmp(b, "Pipfile.lock") == 0 || strcmp(b, "poetry.lock") == 0 ||
        (strncmp(b, "requirements", 12) == 0 && ends_ci(b, ".txt"))) f |= REAPER_PY_EXIT_METADATA;
    if (ends_ci(p, ".spec") && has_ci(b, "pyinstaller")) f |= REAPER_PY_EXIT_BUNDLE;
    return f;
}
unsigned reaper_python_exit_text_flags(const char *p, const char *s) {
    unsigned f = 0;
    if (!p || !s) return 0;
    if (workflow(p) && (has_ci(s, "actions/setup-python") || has_ci(s, "pip install") ||
        has_ci(s, "python -m") || has_ci(s, "python3 ") || has_ci(s, "python.exe"))) f |= REAPER_PY_EXIT_CI;
    if (build_file(p)) {
        if (has_ci(s, "pip install") || has_ci(s, "python -m") || has_ci(s, "python3") ||
            has_ci(s, "python ") || has_ci(s, "python\\n") || has_ci(s, "python\\t") || has_ci(s, "python.exe") || has_ci(s, "python3_executable") ||
            has_ci(s, "python_executable") || has_ci(s, "pyinstaller") ||
            has_ci(s, "find_package(python")) f |= REAPER_PY_EXIT_BUILD;
        if (has_ci(s, "python3.dll") || has_ci(s, "python312.dll") ||
            has_ci(s, "python311.dll") || has_ci(s, "python310.dll") ||
            has_ci(s, "pyinstaller")) f |= REAPER_PY_EXIT_BUNDLE;
    }
    return f;
}
int reaper_python_exit_self_test(void) {
    if (!(reaper_python_exit_path_flags("src/tool.py") & REAPER_PY_EXIT_SOURCE)) return 1;
    if (!(reaper_python_exit_path_flags("pyproject.toml") & REAPER_PY_EXIT_METADATA)) return 2;
    if (!(reaper_python_exit_path_flags("requirements-test.txt") & REAPER_PY_EXIT_METADATA)) return 3;
    if (!(reaper_python_exit_text_flags(".github/workflows/ci.yml", "uses: actions/setup-python@v5\npython -m pip install") & REAPER_PY_EXIT_CI)) return 4;
    if (!(reaper_python_exit_text_flags("scripts/build.sh", "python3 tools/generate.py") & REAPER_PY_EXIT_BUILD)) return 5;
    if (!(reaper_python_exit_text_flags("CMakeLists.txt", "copy python312.dll") & REAPER_PY_EXIT_BUNDLE)) return 6;
    if (reaper_python_exit_text_flags("README.md", "python -m pip install") != 0) return 7;
    if (reaper_python_exit_text_flags(".github/workflows/ci.yml", "run: cmake --build build") != 0) return 8;
    return 0;
}
