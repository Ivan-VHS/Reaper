static int parse_neka_manifest(StreamParser *parser, ReaperNekaManifest *manifest) {
    int have_name = 0;
    int have_version = 0;
    int have_exports = 0;
    if (!expect_text(parser, "neka_manifest", "expected 'neka_manifest'") ||
        !expect_text(parser, "{", "expected '{' after 'neka_manifest'")) {
        return 0;
    }
    skip_separators(parser);
    while (!is_text(peek(parser), "}")) {
        if (is_text(peek(parser), "name")) {
            if (have_name || !manifest_expect(parser, "name") ||
                !parse_manifest_string(parser, manifest->name, sizeof manifest->name)) {
                if (have_name) {
                    stream_error(parser, REAPER_STREAM_ERROR_DUPLICATE, "RPR-NEKA-E0006", "duplicate manifest name field", peek(parser));
                }
                return 0;
            }
            have_name = 1;
        } else if (is_text(peek(parser), "api_version")) {
            if (have_version || !manifest_expect(parser, "api_version") ||
                !parse_manifest_string(parser, manifest->api_version, sizeof manifest->api_version)) {
                if (have_version) {
                    stream_error(parser, REAPER_STREAM_ERROR_DUPLICATE, "RPR-NEKA-E0007", "duplicate manifest api_version field", peek(parser));
                }
                return 0;
            }
            have_version = 1;
        } else if (is_text(peek(parser), "exports")) {
            if (have_exports || !manifest_expect(parser, "exports") ||
                !parse_manifest_exports(parser, manifest)) {
                if (have_exports) {
                    stream_error(parser, REAPER_STREAM_ERROR_DUPLICATE, "RPR-NEKA-E0008", "duplicate manifest exports field", peek(parser));
                }
                return 0;
            }
            have_exports = 1;
        } else {
            stream_error(parser, REAPER_STREAM_ERROR_MANIFEST, "RPR-NEKA-E0009", "unknown manifest field", peek(parser));
            return 0;
        }
        skip_separators(parser);
    }
    if (!expect_text(parser, "}", "expected '}' after manifest")) {
        return 0;
    }
    if (!have_name || !have_version || !have_exports ||
        !valid_identifier_string(manifest->name) ||
        !valid_api_version(manifest->api_version)) {
        stream_error(parser, REAPER_STREAM_ERROR_MANIFEST, "RPR-NEKA-E0010", "manifest requires a valid name, major.minor API version and non-empty exports", peek(parser));
        return 0;
    }
    skip_separators(parser);
    if (peek(parser) != NULL) {
        stream_error(parser, REAPER_STREAM_ERROR_MANIFEST, "RPR-NEKA-E0011", "unexpected content after manifest", peek(parser));
        return 0;
    }
    return 1;
}

int reaper_neka_validate_source(
    const char *path,
    const char *source,
    ReaperNekaManifest *out_manifest,
    ReaperStreamError *error
) {
    char extension_code[REAPER_SOURCE_EXTENSION_MAX_CODE_LENGTH + 1u];
    size_t extension_length = 0u;
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    StreamParser parser;
    int success;

    if (error != NULL) {
        memset(error, 0, sizeof *error);
    }
    if (path == NULL || source == NULL || out_manifest == NULL || error == NULL) {
        if (error != NULL) {
            error->code = REAPER_STREAM_ERROR_ARGUMENT;
            (void)snprintf(error->stable_code, sizeof error->stable_code, "RPR-NEKA-E0000");
            (void)snprintf(error->message, sizeof error->message, "path, source, output and error are required");
        }
        return 0;
    }
    memset(out_manifest, 0, sizeof *out_manifest);
    if (reaper_source_extension_extract(
            path, extension_code, sizeof extension_code, &extension_length) !=
            REAPER_SOURCE_EXTENSION_OK ||
        extension_length != 4u || strcmp(extension_code, "neka") != 0) {
        error->code = REAPER_STREAM_ERROR_MANIFEST;
        (void)snprintf(error->stable_code, sizeof error->stable_code, "RPR-NEKA-E0012");
        (void)snprintf(error->message, sizeof error->message, "extension module path must use the composite .neka.rpr suffix");
        return 0;
    }
    if (!reaper_lex(source, &tokens, &lex_error)) {
        error->code = REAPER_STREAM_ERROR_LEX;
        (void)snprintf(error->stable_code, sizeof error->stable_code, "RPR-NEKA-L0000");
        (void)snprintf(error->message, sizeof error->message, "%s", lex_error.message);
        error->span.line = lex_error.line;
        error->span.column = lex_error.column;
        return 0;
    }
    parser.source = source;
    parser.tokens = &tokens;
    parser.position = 0u;
    parser.error = error;
    skip_separators(&parser);
    success = parse_neka_manifest(&parser, out_manifest);
    reaper_tokens_free(&tokens);
    if (!success) {
        memset(out_manifest, 0, sizeof *out_manifest);
    }
    return success;
}

const char *reaper_stream_error_code_name(ReaperStreamErrorCode code) {
    switch (code) {
        case REAPER_STREAM_ERROR_NONE: return "none";
        case REAPER_STREAM_ERROR_ARGUMENT: return "argument";
        case REAPER_STREAM_ERROR_LEX: return "lex";
        case REAPER_STREAM_ERROR_SYNTAX: return "syntax";
        case REAPER_STREAM_ERROR_LIMIT: return "limit";
        case REAPER_STREAM_ERROR_DUPLICATE: return "duplicate";
        case REAPER_STREAM_ERROR_MANIFEST: return "manifest";
        default: return "unknown";
    }
}
