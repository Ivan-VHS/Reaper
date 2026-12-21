#include "vhs_language_gate.h"

#include <assert.h>
#include <stdio.h>

static int run_case(const char *plan, const char *languages, const char *changed,
                    const char *repository)
{
    FILE *output = tmpfile();
    FILE *errors = tmpfile();
    int result;
    assert(output != NULL && errors != NULL);
    result = vhs_language_gate_validate(plan, languages, changed, repository, output, errors);
    (void)fclose(output);
    (void)fclose(errors);
    return result;
}


static void assert_path_language(const char *path, const char *language)
{
    char accepted_plan[2048];
    char missing_plan[2048];
    char changed[8192];
    (void)snprintf(accepted_plan, sizeof(accepted_plan),
        "{\"schema\":\"vhs.task-language-plan.v1\",\"task_id\":\"language-map-test\","
        "\"repository\":\"Ivan-VHS/Reaper\",\"task_kind\":\"code\","
        "\"primary_workstream\":\"language-engineering\",\"primary_language\":\"c\","
        "\"selected_languages\":[\"c\",\"%s\"],"
        "\"rationale\":\"Reaper owns semantics; C implements the tested native anchor.\"}",
        language);
    (void)snprintf(missing_plan, sizeof(missing_plan),
        "{\"schema\":\"vhs.task-language-plan.v1\",\"task_id\":\"language-map-test\","
        "\"repository\":\"Ivan-VHS/Reaper\",\"task_kind\":\"code\","
        "\"primary_workstream\":\"language-engineering\",\"primary_language\":\"c\","
        "\"selected_languages\":[\"c\"],"
        "\"rationale\":\"Reaper owns semantics; C implements the tested native anchor.\"}");
    (void)snprintf(changed, sizeof(changed), "src/vhs_language_gate.c\n%s\n", path);
    assert(run_case(missing_plan, "{\"C\":1234}", changed, "Ivan-VHS/Reaper") != 0);
    assert(run_case(accepted_plan, "{\"C\":1234}", changed, "Ivan-VHS/Reaper") == 0);
}

static void assert_language_inventory(void)
{
    static const struct {
        const char *path;
        const char *language;
    } cases[] = {
        {"src/module.ptl", "pytyliki"},
        {"src/module.rpr", "reaper"},
        {"src/module.ka", "reaper"},
        {"src/module.most", "reaper"},
        {"src/module.most-uk", "reaper"},
        {"src/module.rclass", "reaper"},
        {"src/module.rflow", "reaper"},
        {"src/module.cpp", "cpp20"},
        {"src/module.rs", "rust"},
        {"src/module.py", "python"},
        {"src/module.js", "javascript"},
        {"src/module.ts", "typescript"},
        {"src/module.go", "go"},
        {"src/module.java", "java"},
        {"src/module.cs", "csharp"},
        {"src/module.swift", "swift"},
        {"src/module.kt", "kotlin"},
        {"src/module.zig", "zig"},
        {"src/module.lua", "lua"},
        {"src/module.rb", "ruby"},
        {"src/module.php", "php"},
        {"src/module.f90", "fortran"},
        {"src/module.jl", "julia"},
        {"src/module.hs", "haskell"},
        {"src/module.ml", "ocaml"},
        {"src/module.erl", "erlang"},
        {"src/module.ex", "elixir"},
        {"src/module.dart", "dart"},
        {"src/module.sc", "scala"},
        {"src/module.sh", "bash"},
        {"src/module.psm1", "powershell"},
        {"src/module.sql", "sql"},
        {"src/module.wasm", "wasm"},
        {"src/module.opl", "opl"},
        {"src/module.oplag", "oplag"},
        {"src/module.vnt", "ventu"},
        {"src/module.vas", "ventu-audio-script"},
        {"src/module.yni", "yni"},
        {"src/module.pl", "perl"},
        {"src/module.nim", "nim"},
        {"src/module.clj", "clojure"},
        {"src/module.elm", "elm"},
        {"src/module.sol", "solidity"},
        {"src/module.move", "move"},
        {"src/module.wat", "webassembly-text"},
        {"src/module.r", "r"},
        {"src/module.asm", "assembly"},
        {"src/module.bat", "batch"}
    };
    size_t index;
    for (index = 0U; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        assert_path_language(cases[index].path, cases[index].language);
    }
}

int main(void)
{
    const char *languages = "{\"C\":1234,\"Python\":456,\"C++\":789}";

    const char *cpp_header =
        "{\"schema\":\"vhs.task-language-plan.v1\",\"task_id\":\"header-test\","
        "\"repository\":\"Ivan-VHS/Reaper\",\"task_kind\":\"code\","
        "\"primary_workstream\":\"language-engineering\",\"primary_language\":\"cpp20\","
        "\"selected_languages\":[\"c\",\"cpp20\"],"
        "\"rationale\":\"C and C++ headers share an explicit native header boundary.\"}";
    const char *good =
        "{\"schema\":\"vhs.task-language-plan.v1\",\"task_id\":\"gate-test\","
        "\"repository\":\"Ivan-VHS/Reaper\",\"task_kind\":\"code\","
        "\"primary_workstream\":\"language-engineering\",\"primary_language\":\"reaper\","
        "\"selected_languages\":[\"c\",\"reaper\"],"
        "\"rationale\":\"Reaper owns semantics; C implements the native anchor.\"}";
    const char *missing_c =
        "{\"schema\":\"vhs.task-language-plan.v1\",\"task_id\":\"gate-test\","
        "\"repository\":\"Ivan-VHS/Reaper\",\"task_kind\":\"code\","
        "\"primary_workstream\":\"language-engineering\",\"primary_language\":\"reaper\","
        "\"selected_languages\":[\"reaper\"],"
        "\"rationale\":\"Reaper owns source semantics and the change is executable.\"}";
    const char *wrong_repo =
        "{\"schema\":\"vhs.task-language-plan.v1\",\"task_id\":\"gate-test\","
        "\"repository\":\"Ivan-VHS/DAK\",\"task_kind\":\"code\","
        "\"primary_workstream\":\"language-engineering\",\"primary_language\":\"reaper\","
        "\"selected_languages\":[\"c\",\"reaper\"],"
        "\"rationale\":\"Reaper owns semantics; C implements the native anchor.\"}";
    const char *docs =
        "{\"schema\":\"vhs.task-language-plan.v1\",\"task_id\":\"docs-only\","
        "\"repository\":\"Ivan-VHS/Reaper\",\"task_kind\":\"non-code\","
        "\"primary_workstream\":\"language-engineering\",\"primary_language\":\"reaper\","
        "\"selected_languages\":[\"reaper\"],"
        "\"rationale\":\"Documentation and schemas only; no executable source is changed.\"}";

    assert(run_case(good, languages, "tools/gate.c\npolicy/compiler.rpr\nREADME.md\n",
                    "Ivan-VHS/Reaper") == 0);
    assert(run_case(missing_c, languages, "tools/gate.c\npolicy/compiler.rpr\n",
                    "Ivan-VHS/Reaper") != 0);
    assert(run_case(good, languages, "policy/compiler.rpr\n", "Ivan-VHS/Reaper") != 0);
    assert(run_case(good, languages, "tests/test_only.c\n", "Ivan-VHS/Reaper") != 0);
    assert(run_case(good, languages, "src/gate.c\nscripts/check.py\n", "Ivan-VHS/Reaper") != 0);
    assert(run_case("{\"schema\":\"vhs.task-language-plan.v1\",\"task_id\":\"cpp-case\","
                    "\"repository\":\"Ivan-VHS/Reaper\",\"task_kind\":\"code\","
                    "\"primary_workstream\":\"hardware-native-engineering\","
                    "\"primary_language\":\"cpp20\",\"selected_languages\":[\"c\",\"cpp20\"],"
                    "\"rationale\":\"C++20 owns the domain source and C provides the native anchor.\"}",
                    languages, "src/gate.c\nsrc/native.cpp\n", "Ivan-VHS/Reaper") == 0);
    assert(run_case(wrong_repo, languages, "src/gate.c\n", "Ivan-VHS/Reaper") != 0);
    assert(run_case(docs, languages, "docs/policy.md\nschemas/policy.json\n",
                    "Ivan-VHS/Reaper") == 0);
    const char *polyglot =
        "{\"schema\":\"vhs.task-language-plan.v1\",\"task_id\":\"polyglot-test\","
        "\"repository\":\"Ivan-VHS/Reaper\",\"task_kind\":\"code\","
        "\"primary_workstream\":\"language-engineering\",\"primary_language\":\"reaper\","
        "\"selected_languages\":[\"c\",\"reaper\",\"yni\",\"ocaml\",\"erlang\",\"webassembly\",\"cpp20\"],"
        "\"rationale\":\"Reaper owns source policy; C anchors the validator and declared DSLs are checked.\"}";
    assert(run_case(polyglot, languages,
                    "tools/gate.c\nlanguage/federation.yni\nsrc/reader.ml\nsrc/reader.mli\n"
                    "src/beam.erl\nsrc/beam.hrl\nsrc/instructions.wat\nsrc/instructions.wast\nsrc/common.hxx\n",
                    "Ivan-VHS/Reaper") == 0);
    assert(run_case(good, languages, "tools/gate.c\nlanguage/federation.yni\n",
                    "Ivan-VHS/Reaper") != 0);
    assert(run_case(good, languages, "examples/demo.c\npolicy/compiler.rpr\n",
                    "Ivan-VHS/Reaper") != 0);
    assert(run_case(good, languages, "docs/demo.c\npolicy/compiler.rpr\n",
                    "Ivan-VHS/Reaper") != 0);
    assert(run_case(good, languages, "generated/demo.c\npolicy/compiler.rpr\n",
                    "Ivan-VHS/Reaper") != 0);
    assert(run_case(good, languages, "fixtures/demo.c\npolicy/compiler.rpr\n",
                    "Ivan-VHS/Reaper") != 0);
    assert(run_case(good, languages, "vendor/demo.c\npolicy/compiler.rpr\n",
                    "Ivan-VHS/Reaper") != 0);
    assert(run_case(good, languages, "third_party/demo.c\npolicy/compiler.rpr\n",
                    "Ivan-VHS/Reaper") != 0);
    assert(run_case(good, languages, ".github/demo.c\npolicy/compiler.rpr\n",
                    "Ivan-VHS/Reaper") != 0);
    assert(run_case(polyglot, languages, "tools/gate.c\nsrc/reader.ml\n",
                    "Ivan-VHS/Reaper") != 0);
    assert(run_case(docs, languages, "src/gate.c\n", "Ivan-VHS/Reaper") != 0);
    assert(run_case(good, "[]", "src/gate.c\n", "Ivan-VHS/Reaper") != 0);
    assert(run_case(good, "{\"C\":12,}", "src/gate.c\n", "Ivan-VHS/Reaper") != 0);
    assert(run_case(good, languages, "src/../outside.c\n", "Ivan-VHS/Reaper") != 0);
    assert(run_case(good, languages, "src/gate.c\nscripts/check.py\n",
                    "Ivan-VHS/Reaper") != 0);

    assert_language_inventory();
    assert(run_case(good, languages, "src/vhs_language_gate.c\nsrc/api.h\n",
                    "Ivan-VHS/Reaper") == 0);
    assert(run_case(cpp_header, languages, "src/vhs_language_gate.c\nsrc/api.h\n",
                    "Ivan-VHS/Reaper") == 0);
    (void)puts("VHS_LANGUAGE_GATE_TESTS:PASS");
    return 0;
}
