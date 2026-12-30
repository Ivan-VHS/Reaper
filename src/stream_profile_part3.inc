static int scan_flow_body(StreamParser *parser, ReaperStreamFlow *flow) {
    const ReaperToken *open = peek(parser);
    unsigned brace_depth = 0u;
    unsigned paren_depth = 0u;
    unsigned bracket_depth = 0u;
    int found_pipe = 0;
    if (!is_text(open, "{")) {
        stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0010", "expected '{' before flow body", open);
        return 0;
    }
    flow->span.byte_start = open->byte_start;
    flow->span.line = open->line;
    flow->span.column = open->column;

    while (peek(parser) != NULL) {
        const ReaperToken *token = peek(parser);
        if (is_text(token, "{")) {
            ++brace_depth;
        } else if (is_text(token, "}")) {
            if (brace_depth == 0u) {
                stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0011", "unexpected closing brace in flow", token);
                return 0;
            }
            --brace_depth;
            if (brace_depth == 0u) {
                flow->span.byte_end = token->byte_end;
                ++parser->position;
                if (!found_pipe) {
                    stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0012", "flow body must contain at least one '|>' pipeline stage", open);
                    return 0;
                }
                return 1;
            }
        } else if (is_text(token, "(")) {
            ++paren_depth;
        } else if (is_text(token, ")")) {
            if (paren_depth > 0u) {
                --paren_depth;
            }
        } else if (is_text(token, "[")) {
            ++bracket_depth;
        } else if (is_text(token, "]")) {
            if (bracket_depth > 0u) {
                --bracket_depth;
            }
        }

        if (brace_depth == 1u && paren_depth == 0u && bracket_depth == 0u) {
            const size_t saved_position = parser->position;
            if (expect_pipe(parser)) {
                found_pipe = 1;
                if (!add_flow_stage(parser, flow)) {
                    return 0;
                }
                continue;
            }
            parser->position = saved_position;
        }
        ++parser->position;
    }
    stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0013", "flow block is not closed", open);
    return 0;
}

static int parse_flow(StreamParser *parser, ReaperStreamProgram *program) {
    const ReaperToken *start = peek(parser);
    ReaperStreamFlow *flow;
    char return_label[REAPER_STREAM_NAME_MAX];
    if (program->flow_count >= REAPER_STREAM_MAX_FLOWS) {
        stream_error(parser, REAPER_STREAM_ERROR_LIMIT, "RPR-SP-L0004", "source exceeds the 64-flow limit", start);
        return 0;
    }
    flow = &program->flows[program->flow_count];
    memset(flow, 0, sizeof *flow);
    if (!expect_text(parser, "flow", "expected 'flow'") ||
        !expect_identifier(parser, flow->name, sizeof flow->name, "expected flow name") ||
        !parse_parameters(parser, flow) ||
        !expect_arrow(parser)) {
        return 0;
    }

    for (size_t index = 0u; index < program->flow_count; ++index) {
        if (strcmp(program->flows[index].name, flow->name) == 0) {
            stream_error(parser, REAPER_STREAM_ERROR_DUPLICATE, "RPR-SP-E0017", "flow name is already declared in this source", start);
            return 0;
        }
    }

    /* Accept both `-> i32` and `-> exit_code: i32`, including generic result types. */
    if (is_identifier(peek(parser)) && is_text(peek_next(parser), ":")) {
        if (!copy_token_text(return_label, sizeof return_label, peek(parser))) {
            stream_error(parser, REAPER_STREAM_ERROR_LIMIT, "RPR-SP-L0005", "result label exceeds the native profile limit", peek(parser));
            return 0;
        }
        parser->position += 2u;
    }
    if (!parse_type(parser, flow->output_type, sizeof flow->output_type, 0u)) {
        return 0;
    }

    if (!scan_flow_body(parser, flow)) {
        return 0;
    }
    ++program->flow_count;
    return 1;
}

static int parse_stage_declaration(StreamParser *parser, ReaperStreamProgram *program) {
    const ReaperToken *start = peek(parser);
    char stage_name[REAPER_STREAM_NAME_MAX];
    char ignored_name[REAPER_STREAM_NAME_MAX];
    char ignored_type[REAPER_STREAM_TYPE_MAX];
    if (!expect_text(parser, "stage", "expected 'stage'") ||
        !expect_identifier(parser, stage_name, sizeof stage_name, "expected stage name") ||
        !expect_text(parser, "(", "expected '(' after stage name")) {
        return 0;
    }
    if (!is_text(peek(parser), ")")) {
        if (!expect_identifier(parser, ignored_name, sizeof ignored_name, "expected stage parameter name") ||
            !expect_text(parser, ":", "expected ':' after stage parameter") ||
            !parse_type(parser, ignored_type, sizeof ignored_type, 0u)) {
            return 0;
        }
        while (is_text(peek(parser), ",")) {
            ++parser->position;
            if (!expect_identifier(parser, ignored_name, sizeof ignored_name, "expected stage parameter name") ||
                !expect_text(parser, ":", "expected ':' after stage parameter") ||
                !parse_type(parser, ignored_type, sizeof ignored_type, 0u)) {
                return 0;
            }
        }
    }
    if (!expect_text(parser, ")", "expected ')' after stage parameters") ||
        !expect_arrow(parser) ||
        !parse_type(parser, ignored_type, sizeof ignored_type, 0u)) {
        return 0;
    }

    /* Optional pre/post blocks are declarative and remain unexecuted here. */
    if (is_text(peek(parser), "pre")) {
        ++parser->position;
        if (!skip_balanced_block(parser)) {
            return 0;
        }
    }
    if (is_text(peek(parser), "post")) {
        ++parser->position;
        if (!skip_balanced_block(parser)) {
            return 0;
        }
    }
    if (!skip_balanced_block(parser)) {
        return 0;
    }
    (void)start;
    ++program->stage_declaration_count;
    return 1;
}

static int parse_program(StreamParser *parser, ReaperStreamProgram *program) {
    skip_separators(parser);
    while (peek(parser) != NULL) {
        const ReaperToken *token = peek(parser);
        if (is_text(token, "flow")) {
            if (!parse_flow(parser, program)) {
                return 0;
            }
        } else if (is_text(token, "stage")) {
            if (!parse_stage_declaration(parser, program)) {
                return 0;
            }
        } else {
            stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0015", "only flow and stage declarations are accepted by this profile parser", token);
            return 0;
        }
        skip_separators(parser);
    }
    if (program->flow_count == 0u) {
        stream_error(parser, REAPER_STREAM_ERROR_SYNTAX, "RPR-SP-E0016", "profile source must declare at least one flow", NULL);
        return 0;
    }
    return 1;
}

