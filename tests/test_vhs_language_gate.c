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

int main(void)
{
    const char *languages = "{\"C\":1234,\"Python\":456,\"C++\":789}";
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
    (void)puts("VHS_LANGUAGE_GATE_TESTS:PASS");
    return 0;
}
