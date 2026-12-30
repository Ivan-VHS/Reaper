static int parse_type(StreamParser *parser, char *destination, size_t capacity, unsigned depth) {
    const ReaperToken *first = peek(parser);
    size_t start;
    size_t end;
    unsigned nested = 0u;
    if (depth > 16u || !is_identifier(first)) {
        stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0004", "expected a bounded type name", first);
        return 0;
    }
    start = first->byte_start;
    end = first->byte_end;
    ++parser->position;

    if (is_text(peek(parser), "<")) {
        ++parser->position;
        nested = 1u;
        if (!parse_type(parser, destination, capacity, depth + 1u)) {
            return 0;
        }
        while (is_text(peek(parser), ",")) {
            ++parser->position;
            if (!parse_type(parser, destination, capacity, depth + 1u)) {
                return 0;
            }
        }
        if (!is_text(peek(parser), ">")) {
            stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0005", "expected '>' to close generic type", peek(parser));
            return 0;
        }
        end = peek(parser)->byte_end;
        ++parser->position;
    }
    (void)nested;

    if (end < start || end - start >= capacity) {
        stream_error(parser, REAPER_STREAM_ERROR_LIMIT, "RPR-SP-L0001", "type expression exceeds the native profile limit", first);
        return 0;
    }
    memcpy(destination, parser->source + start, end - start);
    destination[end - start] = '\0';
    return 1;
}

static int parse_parameters(StreamParser *parser, ReaperStreamFlow *flow) {
    if (!expect_text(parser, "(", "expected '(' after flow name")) {
        return 0;
    }
    if (is_text(peek(parser), ")")) {
        ++parser->position;
        return 1;
    }

    if (!expect_identifier(parser, flow->first_parameter, sizeof flow->first_parameter, "expected parameter name")) {
        return 0;
    }
    if (!expect_text(parser, ":", "expected ':' after parameter name")) {
        return 0;
    }
    if (!parse_type(parser, flow->input_type, sizeof flow->input_type, 0u)) {
        return 0;
    }

    while (is_text(peek(parser), ",")) {
        ++parser->position;
        char ignored_name[REAPER_STREAM_NAME_MAX];
        char ignored_type[REAPER_STREAM_TYPE_MAX];
        if (!expect_identifier(parser, ignored_name, sizeof ignored_name, "expected parameter name after ','") ||
            !expect_text(parser, ":", "expected ':' after parameter name") ||
            !parse_type(parser, ignored_type, sizeof ignored_type, 0u)) {
            return 0;
        }
    }
    return expect_text(parser, ")", "expected ')' after flow parameters");
}

static int skip_balanced_block(StreamParser *parser) {
    const ReaperToken *open = peek(parser);
    unsigned depth = 0u;
    if (!is_text(open, "{")) {
        stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0006", "expected a braced block", open);
        return 0;
    }
    do {
        const ReaperToken *token = peek(parser);
        if (token == NULL) {
            stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0007", "unterminated block", open);
            return 0;
        }
        if (is_text(token, "{")) {
            ++depth;
        } else if (is_text(token, "}")) {
            if (depth == 0u) {
                stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0008", "unexpected closing brace", token);
                return 0;
            }
            --depth;
        }
        ++parser->position;
    } while (depth != 0u);
    return 1;
}

static int add_flow_stage(StreamParser *parser, ReaperStreamFlow *flow) {
    const ReaperToken *token = peek(parser);
    ReaperStreamStage *stage;
    if (!is_identifier(token)) {
        stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0009", "expected a stage identifier after '|>'", token);
        return 0;
    }
    if (flow->stage_count >= REAPER_STREAM_MAX_STAGES) {
        stream_error(parser, REAPER_STREAM_ERROR_LIMIT, "RPR-SP-L0002", "flow exceeds the 128-stage limit", token);
        return 0;
    }
    stage = &flow->stages[flow->stage_count];
    if (!copy_token_text(stage->name, sizeof stage->name, token)) {
        stream_error(parser, REAPER_STREAM_ERROR_LIMIT, "RPR-SP-L0003", "stage identifier exceeds the native profile limit", token);
        return 0;
    }
    stage->span.byte_start = token->byte_start;
    stage->span.byte_end = token->byte_end;
    stage->span.line = token->line;
    stage->span.column = token->column;
    ++flow->stage_count;
    ++parser->position;
    return 1;
}

