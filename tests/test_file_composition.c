#include "reaper/file_composition.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_extension_composition_and_filename(void) {
    const char *atoms[] = {"ne", ".ka"};
    char suffix[REAPER_FILE_EXTENSION_MAX_BYTES];
    char compound[REAPER_FILE_EXTENSION_MAX_BYTES];
    char language[8];
    ReaperComposeError error;
    assert(reaper_file_extension_compose(atoms, 2u, suffix, sizeof suffix, &error) == REAPER_COMPOSE_OK);
    assert(strcmp(suffix, "neka") == 0);
    assert(reaper_file_extension_parse("src/code.neka.rpr", compound, sizeof compound,
        language, sizeof language, &error) == REAPER_COMPOSE_OK);
    assert(strcmp(compound, "neka") == 0);
    assert(strcmp(language, "rpr") == 0);
    assert(reaper_file_extension_parse("plain.rpr", compound, sizeof compound,
        language, sizeof language, &error) == REAPER_COMPOSE_OK);
    assert(compound[0] == '\0');
}

static void test_extension_accepts_open_codes_and_repeated_pairs(void) {
    const char *custom[] = {"qz", "NE", "qz"};
    const char *repeated[] = {"ne", "ne"};
    const char *invalid[] = {"n3"};
    char suffix[REAPER_FILE_EXTENSION_MAX_BYTES];
    ReaperComposeError error;
    assert(reaper_file_extension_compose(custom, 3u, suffix, sizeof suffix, &error) == REAPER_COMPOSE_OK);
    assert(strcmp(suffix, "qzneqz") == 0);
    assert(reaper_file_extension_compose(repeated, 2u, suffix, sizeof suffix, &error) == REAPER_COMPOSE_OK);
    assert(strcmp(suffix, "nene") == 0);
    assert(reaper_file_extension_compose(invalid, 1u, suffix, sizeof suffix, &error) == REAPER_COMPOSE_UNSUPPORTED_ATOM);
}

static void test_content_classification(void) {
    static const char neural_doc[] = "# Neural module overview\nA neural model uses tensor activation and gradient updates.\nThe inference layer applies learned weights.\n";
    static const char neural_code[] = "craft neural_step(input) {\n  make tensor := activation(input)\n  yield inference(tensor)\n}\n";
    static const char ordinary[] = "craft add(a, b) {\n  yield a + b\n}\n";
    assert(reaper_source_classify(neural_doc, sizeof neural_doc - 1u, NULL) == REAPER_SOURCE_NEURAL);
    assert(reaper_source_classify(neural_code, sizeof neural_code - 1u, NULL) == REAPER_SOURCE_NEURAL);
    assert(reaper_source_classify(ordinary, sizeof ordinary - 1u, NULL) == REAPER_SOURCE_OTHER);
}

static void test_dependency_order_and_compound_suffix(void) {
    static const char core_source[] = "# reaper-extension: ne\ncraft neural_core(x) { yield x }\n";
    static const char adapter_source[] = "# reaper-extension: ka\n# knowledge adapter\nmake vocabulary := [\"tensor\"]\n";
    const char *adapter_dependencies[] = {"core"};
    const ReaperNeuralSource modules[] = {
        {"adapter", "ka", adapter_source, sizeof adapter_source - 1u, adapter_dependencies, 1u},
        {"core", "ne", core_source, sizeof core_source - 1u, NULL, 0u}
    };
    char output[4096];
    char extension[REAPER_FILE_EXTENSION_MAX_BYTES];
    size_t output_bytes = 0u;
    ReaperComposeError error;
    assert(reaper_neural_compose(modules, 2u, output, sizeof output,
        &output_bytes, extension, sizeof extension, &error) == REAPER_COMPOSE_OK);
    assert(strcmp(extension, "neka") == 0);
    assert(output_bytes == strlen(output));
    assert(strstr(output, "begin module: core (ne)") < strstr(output, "begin module: adapter (ka)"));
}

static void test_conflicts_missing_dependencies_cycles_and_bounds(void) {
    static const char source_a[] = "# reaper-extension: ne\ncraft neural_a(x) { yield x }\n";
    static const char source_b[] = "# reaper-extension: ne\ncraft neural_b(x) { yield x }\n";
    const char *missing[] = {"absent"};
    const char *cycle_a[] = {"b"};
    const char *cycle_b[] = {"a"};
    const ReaperNeuralSource missing_set[] = {{"a", "ne", source_a, sizeof source_a - 1u, missing, 1u}};
    const ReaperNeuralSource cycle_set[] = {
        {"a", "ne", source_a, sizeof source_a - 1u, cycle_a, 1u},
        {"b", "ne", source_b, sizeof source_b - 1u, cycle_b, 1u}
    };
    const ReaperNeuralSource conflict_set[] = {
        {"a", "ne", source_a, sizeof source_a - 1u, NULL, 0u},
        {"a", "ne", source_b, sizeof source_b - 1u, NULL, 0u}
    };
    char output[4096], extension[REAPER_FILE_EXTENSION_MAX_BYTES];
    size_t bytes = 0u;
    ReaperComposeError error;
    assert(reaper_neural_compose(missing_set, 1u, output, sizeof output, &bytes,
        extension, sizeof extension, &error) == REAPER_COMPOSE_MISSING_DEPENDENCY);
    assert(reaper_neural_compose(cycle_set, 2u, output, sizeof output, &bytes,
        extension, sizeof extension, &error) == REAPER_COMPOSE_DEPENDENCY_CYCLE);
    assert(reaper_neural_compose(conflict_set, 2u, output, sizeof output, &bytes,
        extension, sizeof extension, &error) == REAPER_COMPOSE_CONFLICTING_MODULE);
    {
        const ReaperNeuralSource single[] = {
            {"a", "ne", source_a, sizeof source_a - 1u, NULL, 0u}
        };
        assert(reaper_neural_compose(single, 1u, output, 8u, &bytes,
            extension, sizeof extension, &error) == REAPER_COMPOSE_CAPACITY_EXCEEDED);
    }
}

int main(void) {
    test_extension_composition_and_filename();
    test_extension_accepts_open_codes_and_repeated_pairs();
    test_content_classification();
    test_dependency_order_and_compound_suffix();
    test_conflicts_missing_dependencies_cycles_and_bounds();
    puts("file composition tests passed");
    return 0;
}
