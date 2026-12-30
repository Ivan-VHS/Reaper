int reaper_stream_parse_source(
    const char *source,
    ReaperStreamProgram *out_program,
    ReaperStreamError *error
) {
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    StreamParser parser;
    size_t index;
    int success;

    if (error != NULL) {
        memset(error, 0, sizeof *error);
    }
    if (source == NULL || out_program == NULL || error == NULL) {
        if (error != NULL) {
            error->code = REAPER_STREAM_ERROR_ARGUMENT;
            (void)snprintf(error->stable_code, sizeof error->stable_code, "RPR-SP-E0000");
            (void)snprintf(error->message, sizeof error->message, "source, output and error are required");
        }
        return 0;
    }
    memset(out_program, 0, sizeof *out_program);
    if (!reaper_lex(source, &tokens, &lex_error)) {
        error->code = REAPER_STREAM_ERROR_LEX;
        (void)snprintf(error->stable_code, sizeof error->stable_code, "RPR-SP-L0000");
        (void)snprintf(error->message, sizeof error->message, "%s", lex_error.message);
        error->span.line = lex_error.line;
        error->span.column = lex_error.column;
        return 0;
    }

    parser.source = source;
    parser.tokens = &tokens;
    parser.position = 0u;
    parser.error = error;
    success = parse_program(&parser, out_program);
    for (index = 0u; success && index < out_program->flow_count; ++index) {
        if (out_program->flows[index].stage_count == 0u) {
            success = 0;
        }
    }
    reaper_tokens_free(&tokens);
    if (!success) {
        memset(out_program, 0, sizeof *out_program);
    }
    return success;
}

static int ascii_letter(unsigned char value) {
    return (value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
        (value >= (unsigned char)'a' && value <= (unsigned char)'z');
}

static int ascii_digit(unsigned char value) {
    return value >= (unsigned char)'0' && value <= (unsigned char)'9';
}

static int valid_identifier_string(const char *value) {
    size_t index;
    if (value == NULL || value[0] == '\0' ||
        !(ascii_letter((unsigned char)value[0]) || value[0] == '_')) {
        return 0;
    }
    for (index = 1u; value[index] != '\0'; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (!(ascii_letter(ch) || ascii_digit(ch) || ch == (unsigned char)'_')) {
            return 0;
        }
    }
    return 1;
}

static int valid_api_version(const char *version) {
    unsigned dots = 0u;
    int previous_digit = 0;
    size_t index;
    if (version == NULL || version[0] == '\0') {
        return 0;
    }
    for (index = 0u; version[index] != '\0'; ++index) {
        const unsigned char ch = (unsigned char)version[index];
        if (ascii_digit(ch)) {
            previous_digit = 1;
        } else if (ch == '.' && previous_digit && dots == 0u) {
            ++dots;
            previous_digit = 0;
        } else {
            return 0;
        }
    }
    return dots == 1u && previous_digit;
}

static int manifest_expect(StreamParser *parser, const char *field) {
    if (!is_text(peek(parser), field)) {
        stream_error(parser, REAPER_STREAM_ERROR_MANIFEST, "RPR-NEKA-E0001", "unexpected or unknown manifest field", peek(parser));
        return 0;
    }
    ++parser->position;
    return expect_text(parser, ":", "expected ':' after manifest field");
}

static int parse_manifest_string(StreamParser *parser, char *destination, size_t capacity) {
    const ReaperToken *token = peek(parser);
    if (token == NULL || token->kind != REAPER_TOK_STRING || !copy_token_text(destination, capacity, token)) {
        stream_error(parser, REAPER_STREAM_ERROR_MANIFEST, "RPR-NEKA-E0002", "expected a bounded string value in manifest", token);
        return 0;
    }
    ++parser->position;
    return 1;
}

static int parse_manifest_exports(StreamParser *parser, ReaperNekaManifest *manifest) {
    if (!expect_text(parser, "[", "expected '[' before exports")) {
        return 0;
    }
    while (is_text(peek(parser), "\n")) {
        ++parser->position;
    }
    while (!is_text(peek(parser), "]")) {
        char name[REAPER_STREAM_NAME_MAX];
        size_t index;
        if (manifest->export_count >= REAPER_NEKA_MAX_EXPORTS) {
            stream_error(parser, REAPER_STREAM_ERROR_LIMIT, "RPR-NEKA-L0001", "manifest exceeds the 64-export limit", peek(parser));
            return 0;
        }
        if (!parse_manifest_string(parser, name, sizeof name) || !valid_identifier_string(name)) {
            stream_error(parser, REAPER_STREAM_ERROR_MANIFEST, "RPR-NEKA-E0003", "export names must be plain identifiers", peek(parser));
            return 0;
        }
        for (index = 0u; index < manifest->export_count; ++index) {
            if (strcmp(manifest->exports[index], name) == 0) {
                stream_error(parser, REAPER_STREAM_ERROR_DUPLICATE, "RPR-NEKA-E0004", "manifest contains a duplicate export", peek(parser));
                return 0;
            }
        }
        (void)snprintf(manifest->exports[manifest->export_count], REAPER_STREAM_NAME_MAX, "%s", name);
        ++manifest->export_count;

        while (is_text(peek(parser), "\n")) {
            ++parser->position;
        }
        if (is_text(peek(parser), "]")) {
            break;
        }
        if (!is_text(peek(parser), ",")) {
            stream_error(parser, REAPER_STREAM_ERROR_MANIFEST, "RPR-NEKA-E0005", "expected ',' between export names", peek(parser));
            return 0;
        }
        ++parser->position;
        while (is_text(peek(parser), "\n")) {
            ++parser->position;
        }
        if (is_text(peek(parser), "]")) {
            stream_error(parser, REAPER_STREAM_ERROR_MANIFEST, "RPR-NEKA-E0005", "trailing comma is not allowed in exports", peek(parser));
            return 0;
        }
    }
    ++parser->position;
    if (manifest->export_count == 0u) {
        stream_error(parser, REAPER_STREAM_ERROR_MANIFEST, "RPR-NEKA-E0003", "manifest exports must contain at least one identifier", peek(parser));
        return 0;
    }
    return 1;
}

