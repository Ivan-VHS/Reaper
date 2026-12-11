#include "audit.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    assert(reaper_python_exit_self_test() == 0);
    assert(reaper_python_exit_path_flags("tests/test_runtime.py") & REAPER_PY_EXIT_SOURCE);
    assert(reaper_python_exit_path_flags("requirements-dev.txt") & REAPER_PY_EXIT_METADATA);
    assert(reaper_python_exit_text_flags(".github/workflows/native.yml", "uses: actions/setup-python@v5") & REAPER_PY_EXIT_CI);
    assert(reaper_python_exit_text_flags("docs/guide.md", "python -m pip install") == 0);
    assert(reaper_python_exit_text_flags(".github/workflows/native.yml", "run: cmake --build build") == 0);
    assert(reaper_python_exit_text_flags("scripts/verify.sh", "PYTHON=python3") & REAPER_PY_EXIT_BUILD);
    puts("native Python-exit audit tests: PASS");
    return 0;
}
