static void stream_error(
    StreamParser *parser,
    ReaperStreamErrorCode code,
    const char *stable_code,
    const char *message,
    const ReaperToken *token
) {
    if (parser == NULL || parser->error == NULL || parser->error->code != REAPER_STREAM_ERROR_NONE) {
        return;
    }
    parser->error->code = code;
    (void)snprintf(parser->error->stable_code, sizeof parser->error->stable_code, "%s", stable_code);
    (void)snprintf(parser->error->message, sizeof parser->error->message, "%s", message);
    if (token != NULL) {
        parser->error->span.byte_start = token->byte_start;
        parser->error->span.byte_end = token->byte_end;
        parser->error->span.line = token->line;
        parser->error->span.column = token->column;
    }
}

static const ReaperToken *peek(const StreamParser *parser) {
    if (parser == NULL || parser->tokens == NULL || parser->position >= parser->tokens->length) {
        return NULL;
    }
    return &parser->tokens->items[parser->position];
}

static const ReaperToken *peek_next(const StreamParser *parser) {
    if (parser == NULL || parser->tokens == NULL || parser->position + 1u >= parser->tokens->length) {
        return NULL;
    }
    return &parser->tokens->items[parser->position + 1u];
}

static int is_text(const ReaperToken *token, const char *text) {
    return token != NULL && token->text != NULL && strcmp(token->text, text) == 0;
}

static void skip_separators(StreamParser *parser) {
    while (is_text(peek(parser), "\n") || is_text(peek(parser), ",") || is_text(peek(parser), ";")) {
        ++parser->position;
    }
}

static int is_identifier(const ReaperToken *token) {
    return token != NULL && token->kind == REAPER_TOK_IDENTIFIER && token->text != NULL && token->text[0] != '\0';
}

static int copy_token_text(char *destination, size_t capacity, const ReaperToken *token) {
    size_t length;
    if (destination == NULL || capacity == 0u || token == NULL || token->text == NULL) {
        return 0;
    }
    length = strlen(token->text);
    if (length == 0u || length >= capacity) {
        return 0;
    }
    memcpy(destination, token->text, length + 1u);
    return 1;
}

static int expect_text(StreamParser *parser, const char *text, const char *message) {
    const ReaperToken *token = peek(parser);
    if (!is_text(token, text)) {
        stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0001", message, token);
        return 0;
    }
    ++parser->position;
    return 1;
}

static int expect_identifier(StreamParser *parser, char *destination, size_t capacity, const char *message) {
    const ReaperToken *token = peek(parser);
    if (!is_identifier(token) || !copy_token_text(destination, capacity, token)) {
        stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0002", message, token);
        return 0;
    }
    ++parser->position;
    return 1;
}

static int expect_arrow(StreamParser *parser) {
    const ReaperToken *token = peek(parser);
    if (is_text(token, "->")) {
        ++parser->position;
        return 1;
    }
    stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0003", "expected '->' in the Stream Processing profile", token);
    return 0;
}

static int expect_pipe(StreamParser *parser) {
    const ReaperToken *first = peek(parser);
    const ReaperToken *second = peek_next(parser);
    if (is_text(first, "|") && is_text(second, ">") && first->byte_end == second->byte_start) {
        parser->position += 2u;
        return 1;
    }
    if (is_text(first, "|>")) {
        ++parser->position;
        return 1;
    }
    return 0;
}

