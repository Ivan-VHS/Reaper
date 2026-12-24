#include "reaper/stream_profile.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void valid_stream_profile(void) {
    const char *source =
        "stage lex_rpr(input: bytes) -> tokens { }\n"
        "stage parse_ast(input: tokens) -> ast { }\n"
        "flow main(input: stream<bytes>) -> exit_code: i32 {\n"
        "  input |> lex_rpr |> parse_ast |> verify_flow |> emit_code\n"
        "}\n";
    ReaperStreamProgram program;
    ReaperStreamError error;

    assert(reaper_stream_parse_source(source, &program, &error));
    assert(program.flow_count == 1u);
    assert(program.stage_declaration_count == 2u);
    assert(strcmp(program.flows[0].name, "main") == 0);
    assert(strcmp(program.flows[0].first_parameter, "input") == 0);
    assert(strcmp(program.flows[0].input_type, "stream<bytes>") == 0);
    assert(strcmp(program.flows[0].output_type, "i32") == 0);
    assert(program.flows[0].stage_count == 4u);
    assert(strcmp(program.flows[0].stages[0].name, "lex_rpr") == 0);
    assert(strcmp(program.flows[0].stages[3].name, "emit_code") == 0);
    assert(program.flows[0].stages[0].span.line == 4u);
}

static void labelled_and_unlabelled_results(void) {
    const char *labelled = "flow one(value: bytes) -> status: i32 { value |> encode }";
    const char *unlabelled = "flow two(value: bytes) -> i32 { value |> encode }";
    const char *generic = "flow three(value: bytes) -> result<bytes, io_err> { value |> encode }";
    ReaperStreamProgram program;
    ReaperStreamError error;

    assert(reaper_stream_parse_source(labelled, &program, &error));
    assert(strcmp(program.flows[0].output_type, "i32") == 0);
    assert(reaper_stream_parse_source(unlabelled, &program, &error));
    assert(strcmp(program.flows[0].output_type, "i32") == 0);
    assert(reaper_stream_parse_source(generic, &program, &error));
    assert(strcmp(program.flows[0].output_type, "result<bytes, io_err>") == 0);
}

static void invalid_pipe_has_stable_diagnostic(void) {
    const char *source = "flow broken(input: bytes) -> i32 { input |> }";
    ReaperStreamProgram program;
    ReaperStreamError error;
    assert(!reaper_stream_parse_source(source, &program, &error));
    assert(strcmp(error.stable_code, "RPR-SP-E0009") == 0);
    assert(error.span.line == 1u);
    assert(program.flow_count == 0u);
}

static void invalid_utf8_is_rejected(void) {
    const char source[] = { 'f', 'l', 'o', 'w', ' ', (char)0xC3, '(', '\0' };
    ReaperStreamProgram program;
    ReaperStreamError error;
    assert(!reaper_stream_parse_source(source, &program, &error));
    assert(error.code == REAPER_STREAM_ERROR_LEX);
    assert(strcmp(error.stable_code, "RPR-SP-L0000") == 0);
}

static void manifest_validation(void) {
    const char *source =
        "neka_manifest {\n"
        "  name: \"synth_nodes\"\n"
        "  api_version: \"1.0\"\n"
        "  exports: [\"biquad_lp\", \"dc_blocker\"]\n"
        "}\n";
    ReaperNekaManifest manifest;
    ReaperStreamError error;

    if (!reaper_neka_validate_source("extensions/synth_nodes.neka.rpr", source, &manifest, &error)) {
        fprintf(stderr, "manifest failed: %s %s at %zu:%zu\n", error.stable_code, error.message, error.span.line, error.span.column);
        assert(0);
    }
    assert(strcmp(manifest.name, "synth_nodes") == 0);
    assert(strcmp(manifest.api_version, "1.0") == 0);
    assert(manifest.export_count == 2u);
    assert(strcmp(manifest.exports[1], "dc_blocker") == 0);
    assert(!reaper_neka_validate_source("extensions/synth_nodes.rpr", source, &manifest, &error));
    assert(strcmp(error.stable_code, "RPR-NEKA-E0012") == 0);
}

static void duplicate_flow_names_are_rejected(void) {
    const char *source =
        "flow same(value: bytes) -> i32 { value |> encode }\n"
        "flow same(value: bytes) -> i32 { value |> decode }";
    ReaperStreamProgram program;
    ReaperStreamError error;
    assert(!reaper_stream_parse_source(source, &program, &error));
    assert(error.code == REAPER_STREAM_ERROR_DUPLICATE);
    assert(strcmp(error.stable_code, "RPR-SP-E0017") == 0);
}

static void malformed_export_lists_are_rejected(void) {
    const char *missing_comma =
        "neka_manifest { name: \"synth_nodes\" api_version: \"1.0\" exports: [\"one\" \"two\"] }";
    const char *trailing_comma =
        "neka_manifest { name: \"synth_nodes\" api_version: \"1.0\" exports: [\"one\",] }";
    ReaperNekaManifest manifest;
    ReaperStreamError error;
    assert(!reaper_neka_validate_source("synth_nodes.neka.rpr", missing_comma, &manifest, &error));
    assert(strcmp(error.stable_code, "RPR-NEKA-E0005") == 0);
    assert(!reaper_neka_validate_source("synth_nodes.neka.rpr", trailing_comma, &manifest, &error));
    assert(strcmp(error.stable_code, "RPR-NEKA-E0005") == 0);
}

static void generic_types_require_closing_delimiters(void) {
    const char *source = "flow broken(input: bytes) -> result<bytes, io_err { input |> encode }";
    ReaperStreamProgram program;
    ReaperStreamError error;
    assert(!reaper_stream_parse_source(source, &program, &error));
    assert(strcmp(error.stable_code, "RPR-SP-E0005") == 0);
}

static void empty_exports_are_rejected(void) {
    const char *source =
        "neka_manifest { name: \"synth_nodes\" api_version: \"1.0\" exports: [] }";
    ReaperNekaManifest manifest;
    ReaperStreamError error;
    assert(!reaper_neka_validate_source("synth_nodes.neka.rpr", source, &manifest, &error));
    assert(strcmp(error.stable_code, "RPR-NEKA-E0003") == 0);
}

static void duplicate_exports_are_rejected(void) {
    const char *source =
        "neka_manifest { name: \"synth_nodes\" api_version: \"1.0\" "
        "exports: [\"biquad_lp\", \"biquad_lp\"] }";
    ReaperNekaManifest manifest;
    ReaperStreamError error;
    assert(!reaper_neka_validate_source("synth_nodes.neka.rpr", source, &manifest, &error));
    assert(error.code == REAPER_STREAM_ERROR_DUPLICATE);
    assert(strcmp(error.stable_code, "RPR-NEKA-E0004") == 0);
}

int main(void) {
    valid_stream_profile();
    labelled_and_unlabelled_results();
    invalid_pipe_has_stable_diagnostic();
    invalid_utf8_is_rejected();
    manifest_validation();
    duplicate_exports_are_rejected();
    duplicate_flow_names_are_rejected();
    malformed_export_lists_are_rejected();
    generic_types_require_closing_delimiters();
    empty_exports_are_rejected();
    puts("native stream profile: 10 groups passed");
    return 0;
}
