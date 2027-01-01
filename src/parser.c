#include "reaper/ast.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { const ReaperTokenArray *tokens; size_t pos; unsigned depth; ReaperAst *ast; ReaperParseError *error; } Parser;
static int set_error(Parser *p,const char *message){if(p->error){const ReaperToken *t=&p->tokens->items[p->pos < p->tokens->length ? p->pos : p->tokens->length-1];(void)snprintf(p->error->message,sizeof p->error->message,"%s",message);p->error->line=t->line;p->error->column=t->column;}return 0;}
static const ReaperToken *peek(Parser *p){return p->pos<p->tokens->length?&p->tokens->items[p->pos]:NULL;}
static int token_is(Parser *p,const char *s){const ReaperToken *t=peek(p);return t&&strcmp(t->text,s)==0;}
static uint32_t add_node(Parser *p,ReaperAstKind kind,const char *text,uint32_t left,uint32_t right,size_t line,size_t column,size_t byte_start,size_t byte_end){
 if(p->ast->length>=UINT32_MAX)return REAPER_AST_NO_NODE;
 if(p->ast->length==p->ast->capacity){size_t n=p->ast->capacity?p->ast->capacity*2:16;if(n<p->ast->capacity||n>SIZE_MAX/sizeof *p->ast->items)return REAPER_AST_NO_NODE;ReaperAstNode *v=realloc(p->ast->items,n*sizeof *v);if(!v)return REAPER_AST_NO_NODE;p->ast->items=v;p->ast->capacity=n;}
 size_t n=text?strlen(text):0;char *copy=malloc(n+1);if(!copy)return REAPER_AST_NO_NODE;if(n)memcpy(copy,text,n);copy[n]='\0';
 uint32_t id=(uint32_t)p->ast->length++;
 p->ast->items[id]=(ReaperAstNode){
  .kind=kind,.left=left,.right=right,.text=copy,.line=line,.column=column,
  .byte_start=byte_start,.byte_end=byte_end
 };
 return id;
}
static int precedence(const char *s){
 if(!strcmp(s,"::"))return 1;
 if(!strcmp(s,"??"))return 2;
 if(!strcmp(s,"or")||!strcmp(s,"||"))return 3;
 if(!strcmp(s,"and")||!strcmp(s,"&&"))return 4;
 if(!strcmp(s,"==")||!strcmp(s,"!="))return 5;
 if(!strcmp(s,"<")||!strcmp(s,">")||!strcmp(s,"<=")||!strcmp(s,">="))return 6;
 if(!strcmp(s,"|"))return 7;
 if(!strcmp(s,"^"))return 8;
 if(!strcmp(s,"&"))return 9;
 if(!strcmp(s,"<<")||!strcmp(s,">>"))return 10;
 if(!strcmp(s,"+")||!strcmp(s,"-")||!strcmp(s,"+%")||!strcmp(s,"+|"))return 11;
 if(!strcmp(s,"*")||!strcmp(s,"/")||!strcmp(s,"%"))return 12;
 if(!strcmp(s,"**"))return 13;
 return 0;
}
static uint32_t parse_bp(Parser *p,int min_bp);
static uint32_t parse_primary(Parser *p){
 const ReaperToken *t=peek(p);if(!t)return REAPER_AST_NO_NODE;
 if(token_is(p,"-") && p->pos+1u<p->tokens->length){
  const ReaperToken *magnitude=&p->tokens->items[p->pos+1u];
  if(magnitude->kind==REAPER_TOK_NUMBER && strcmp(magnitude->text,"9223372036854775808")==0){
   const char minimum_literal[]="-9223372036854775808";
   const size_t line=t->line,col=t->column,byte_start=t->byte_start;
   const size_t byte_end=magnitude->byte_end;
   uint32_t id;
   p->pos+=2u;
   id=add_node(p,REAPER_AST_INTEGER,minimum_literal,REAPER_AST_NO_NODE,
               REAPER_AST_NO_NODE,line,col,byte_start,byte_end);
   if(id==REAPER_AST_NO_NODE)set_error(p,"out of memory building AST");
   return id;
  }
 }
 if(token_is(p,"-")||token_is(p,"+")||token_is(p,"!")||token_is(p,"not")||token_is(p,"~")){
  char op[16];size_t n=strlen(t->text);if(n>=sizeof op)return REAPER_AST_NO_NODE;memcpy(op,t->text,n+1);size_t line=t->line,col=t->column;++p->pos;
  uint32_t rhs=parse_bp(p,10);if(rhs==REAPER_AST_NO_NODE)return rhs;
  uint32_t id=add_node(p,REAPER_AST_UNARY,op,rhs,REAPER_AST_NO_NODE,line,col,t->byte_start,p->ast->items[rhs].byte_end);if(id==REAPER_AST_NO_NODE)set_error(p,"out of memory building AST");return id;
 }
 if(token_is(p,"(")){
  const ReaperToken *open=peek(p);
  size_t byte_start=open->byte_start,line=open->line,column=open->column;
  ++p->pos;
  uint32_t id=parse_bp(p,1);
  if(id==REAPER_AST_NO_NODE)return id;
  if(!token_is(p,")")){set_error(p,"expected ')' to close expression");return REAPER_AST_NO_NODE;}
  const ReaperToken *close=peek(p);
  p->ast->items[id].byte_start=byte_start;
  p->ast->items[id].byte_end=close->byte_end;
  p->ast->items[id].line=line;
  p->ast->items[id].column=column;
  ++p->pos;
  return id;
 }
 ReaperAstKind kind;
 if(t->kind==REAPER_TOK_CATALOG_OPERATOR){set_error(p,"catalogue operator is reserved; executable semantics are not registered");return REAPER_AST_NO_NODE;}
 if(t->kind==REAPER_TOK_NUMBER)kind=strchr(t->text,'.')?REAPER_AST_DECIMAL:REAPER_AST_INTEGER;
 else if(t->kind==REAPER_TOK_STRING)kind=REAPER_AST_STRING;
 else if(t->kind==REAPER_TOK_IDENTIFIER)kind=REAPER_AST_IDENTIFIER;
 else if(t->kind==REAPER_TOK_KEYWORD&&(!strcmp(reaper_token_canonical_text(t),"true")||!strcmp(reaper_token_canonical_text(t),"false")))kind=REAPER_AST_BOOLEAN;
 else if(t->kind==REAPER_TOK_KEYWORD&&!strcmp(reaper_token_canonical_text(t),"nothing"))kind=REAPER_AST_NULL;
 else{set_error(p,"expected a literal, identifier, or parenthesized expression");return REAPER_AST_NO_NODE;}
 uint32_t id=add_node(p,kind,t->text,REAPER_AST_NO_NODE,REAPER_AST_NO_NODE,t->line,t->column,t->byte_start,t->byte_end);if(id==REAPER_AST_NO_NODE){set_error(p,"out of memory building AST");return id;}++p->pos;return id;
}
static uint32_t parse_bp(Parser *p,int min_bp){
 if(++p->depth>REAPER_PARSE_MAX_DEPTH){--p->depth;set_error(p,"expression nesting limit exceeded");return REAPER_AST_NO_NODE;}
 uint32_t lhs=parse_primary(p);if(lhs==REAPER_AST_NO_NODE){--p->depth;return lhs;}
 for(;;){const ReaperToken *op=peek(p);if(!op)break;if(op->kind==REAPER_TOK_CATALOG_OPERATOR){set_error(p,"catalogue operator is reserved; executable semantics are not registered");--p->depth;return REAPER_AST_NO_NODE;}
  /* Keep the flow token |> distinct from bitwise OR in this expression-only frontend. */
  if(strcmp(op->text,"|")==0&&p->pos+1u<p->tokens->length&&strcmp(p->tokens->items[p->pos+1u].text,">")==0)break;
  int bp=precedence(op->text);if(bp<min_bp||bp==0)break;
  char *name=malloc(strlen(op->text)+1);if(!name){set_error(p,"out of memory parsing operator");--p->depth;return REAPER_AST_NO_NODE;}strcpy(name,op->text);size_t line=op->line,col=op->column;++p->pos;
  int next=bp+(!strcmp(name,"**")?0:1);uint32_t rhs=parse_bp(p,next);if(rhs==REAPER_AST_NO_NODE){free(name);--p->depth;return rhs;}
  uint32_t both=add_node(p,REAPER_AST_BINARY,name,lhs,rhs,line,col,p->ast->items[lhs].byte_start,p->ast->items[rhs].byte_end);free(name);if(both==REAPER_AST_NO_NODE){set_error(p,"out of memory building AST");--p->depth;return both;}lhs=both;
 }
 --p->depth;return lhs;
}
int reaper_parse_expression_with_source(const ReaperTokenArray *tokens,uint32_t source_id,ReaperAst *out,ReaperParseError *error){
 if(!out||!tokens||!tokens->items||tokens->length==0){if(error){snprintf(error->message,sizeof error->message,"tokens and output are required");error->line=1;error->column=1;}return 0;}
 memset(out,0,sizeof *out);out->root=REAPER_AST_NO_NODE;
 out->source_bytes=tokens->items[tokens->length-1].byte_end;
 if(error)memset(error,0,sizeof *error);Parser p={tokens,0,0,out,error};
 out->root=parse_bp(&p,1);if(out->root==REAPER_AST_NO_NODE){reaper_ast_free(out);return 0;}
 while(p.pos<tokens->length&&tokens->items[p.pos].kind==REAPER_TOK_NEWLINE)++p.pos;
 if(p.pos>=tokens->length||tokens->items[p.pos].kind!=REAPER_TOK_EOF){set_error(&p,"unexpected token after expression");reaper_ast_free(out);return 0;}return 1;
}

static int set_error(Parser *parser, const char *message)
{
    if (parser->error != NULL) {
        size_t index = parser->pos < parser->tokens->length
            ? parser->pos
            : parser->tokens->length - 1u;
        const ReaperToken *token = &parser->tokens->items[index];

        (void)snprintf(
            parser->error->message,
            sizeof(parser->error->message),
            "%s",
            message
        );
        parser->error->line = token->line;
        parser->error->column = token->column;
    }

    return 0;
}

static void set_external_error(
    ReaperParseError *error,
    const char *message)
{
    if (error == NULL) {
        return;
    }

    (void)snprintf(error->message, sizeof(error->message), "%s", message);
    error->line = 1u;
    error->column = 1u;
}

static const ReaperToken *peek(Parser *parser)
{
    return parser->pos < parser->tokens->length
        ? &parser->tokens->items[parser->pos]
        : NULL;
}

static int token_is(Parser *parser, const char *text)
{
    const ReaperToken *token = peek(parser);
    return token != NULL && strcmp(token->text, text) == 0;
}

static int reserve_nodes(Parser *parser)
{
    size_t new_capacity;
    size_t bytes;
    ReaperAstNode *new_items;

    if (parser->ast->length < parser->ast->capacity) {
        return 1;
    }

    if (parser->ast->capacity == 0u) {
        new_capacity = 16u;
    } else {
        if (parser->ast->capacity > SIZE_MAX / 2u) {
            return 0;
        }
        new_capacity = parser->ast->capacity * 2u;
    }

    if (new_capacity > SIZE_MAX / sizeof(*parser->ast->items)) {
        return 0;
    }
    bytes = new_capacity * sizeof(*parser->ast->items);

    if (parser->arena != NULL) {
        void *allocation = NULL;
        ReaperMemoryStatus status = reaper_arena_alloc(
            parser->arena,
            bytes,
            _Alignof(ReaperAstNode),
            &allocation
        );

        if (status != REAPER_MEMORY_OK) {
            return 0;
        }
        new_items = (ReaperAstNode *)allocation;
        if (parser->ast->length > 0u) {
            memcpy(
                new_items,
                parser->ast->items,
                parser->ast->length * sizeof(*new_items)
            );
        }
    } else {
        new_items = (ReaperAstNode *)realloc(
            parser->ast->items,
            bytes
        );
        if (new_items == NULL) {
            return 0;
        }
    }

    parser->ast->items = new_items;
    parser->ast->capacity = new_capacity;
    return 1;
}

static char *copy_node_text(Parser *parser, const char *text)
{
    size_t length = text != NULL ? strlen(text) : 0u;
    char *copy;

    if (length == SIZE_MAX) {
        return NULL;
    }

    if (parser->arena != NULL) {
        void *allocation = NULL;
        ReaperMemoryStatus status = reaper_arena_alloc(
            parser->arena,
            length + 1u,
            1u,
            &allocation
        );

        if (status != REAPER_MEMORY_OK) {
            return NULL;
        }
        copy = (char *)allocation;
    } else {
        copy = (char *)malloc(length + 1u);
        if (copy == NULL) {
            return NULL;
        }
    }

    if (length > 0u) {
        memcpy(copy, text, length);
    }
    copy[length] = '\0';
    return copy;
}

static uint32_t add_node(
    Parser *parser,
    ReaperAstKind kind,
    const char *text,
    uint32_t left,
    uint32_t right,
    size_t line,
    size_t column,
    size_t byte_start,
    size_t byte_end)
{
    char *copy;
    uint32_t identifier;

    if (parser->ast->length >= (size_t)UINT32_MAX ||
        !reserve_nodes(parser)) {
        return REAPER_AST_NO_NODE;
    }

    copy = copy_node_text(parser, text);
    if (copy == NULL) {
        return REAPER_AST_NO_NODE;
    }

    identifier = (uint32_t)parser->ast->length;
    parser->ast->items[parser->ast->length++] = (ReaperAstNode){
        .kind = kind,
        .left = left,
        .right = right,
        .text = copy,
        .line = line,
        .column = column,
        .byte_start = byte_start,
        .byte_end = byte_end
    };
    return identifier;
}

static int precedence(const char *text, int expressive_v2)
{
    if (expressive_v2) {
        if (strcmp(text, "::") == 0) return 1;
        if (strcmp(text, "??") == 0) return 2;
        if (strcmp(text, "=+") == 0 || strcmp(text, "=$=") == 0) return 2;
        if (strcmp(text, "or") == 0 || strcmp(text, "||") == 0) return 3;
        if (strcmp(text, "and") == 0 || strcmp(text, "&&") == 0) return 4;
        if (strcmp(text, "==") == 0 || strcmp(text, "!=") == 0) return 5;
        if (strcmp(text, "<") == 0 || strcmp(text, ">") == 0 ||
            strcmp(text, "<=") == 0 || strcmp(text, ">=") == 0) return 6;
        if (strcmp(text, "..") == 0 || strcmp(text, "..<") == 0 ||
            strcmp(text, "..=") == 0) return 7;
        if (strcmp(text, "++") == 0) return 8;
        if (strcmp(text, "|") == 0) return 9;
        if (strcmp(text, "^") == 0) return 10;
        if (strcmp(text, "&") == 0) return 11;
        if (strcmp(text, "<<") == 0 || strcmp(text, ">>") == 0) return 12;
        if (strcmp(text, "+") == 0 || strcmp(text, "-") == 0 ||
            strcmp(text, "+-") == 0 || strcmp(text, "--") == 0 ||
            strcmp(text, "+%") == 0 || strcmp(text, "+|") == 0) return 13;
        if (strcmp(text, "*") == 0 || strcmp(text, "/") == 0 ||
            strcmp(text, "%") == 0) return 14;
        if (strcmp(text, "**") == 0) return 15;
        return 0;
    }
    if (strcmp(text, "::") == 0) return 1;
    if (strcmp(text, "??") == 0 || strcmp(text, "=+") == 0 ||
        strcmp(text, "=$=") == 0) return 2;
    if (strcmp(text, "or") == 0 || strcmp(text, "||") == 0) return 3;
    if (strcmp(text, "and") == 0 || strcmp(text, "&&") == 0) return 4;
    if (strcmp(text, "==") == 0 || strcmp(text, "!=") == 0) return 5;
    if (strcmp(text, "<") == 0 || strcmp(text, ">") == 0 ||
        strcmp(text, "<=") == 0 || strcmp(text, ">=") == 0) return 6;
    if (strcmp(text, "|") == 0) return 7;
    if (strcmp(text, "^") == 0) return 8;
    if (strcmp(text, "&") == 0) return 9;
    if (strcmp(text, "<<") == 0 || strcmp(text, ">>") == 0) return 10;
    if (strcmp(text, "+") == 0 || strcmp(text, "-") == 0 ||
        strcmp(text, "+-") == 0 || strcmp(text, "--") == 0 ||
        strcmp(text, "+%") == 0 || strcmp(text, "+|") == 0) return 11;
    if (strcmp(text, "*") == 0 || strcmp(text, "/") == 0 ||
        strcmp(text, "%") == 0) return 12;
    if (strcmp(text, "**") == 0) return 13;
    return 0;
}

static uint32_t parse_bp(Parser *parser, int min_binding_power);

static uint32_t parse_primary(Parser *parser)
{
    const ReaperToken *token = peek(parser);
    ReaperAstKind kind;

    if (token == NULL) {
        return REAPER_AST_NO_NODE;
    }

    if (token_is(parser, "-") || token_is(parser, "+") ||
        token_is(parser, "!") || token_is(parser, "not") ||
        token_is(parser, "~")) {
        char operation[16];
        size_t operation_length = strlen(token->text);
        size_t line = token->line;
        size_t column = token->column;
        uint32_t right;
        uint32_t identifier;

        if (operation_length >= sizeof(operation)) {
            return REAPER_AST_NO_NODE;
        }

        memcpy(operation, token->text, operation_length + 1u);
        ++parser->pos;
        right = parse_bp(parser, parser->expressive_v2 ? 15 : 10);
        if (right == REAPER_AST_NO_NODE) {
            return right;
        }

        identifier = add_node(
            parser,
            REAPER_AST_UNARY,
            operation,
            right,
            REAPER_AST_NO_NODE,
            line,
            column,
            token->byte_start,
            parser->ast->items[right].byte_end
        );
        if (identifier == REAPER_AST_NO_NODE) {
            set_error(parser, "out of memory building AST");
        }
        return identifier;
    }

    if (token_is(parser, "(")) {
        const ReaperToken *opening = token;
        size_t byte_start = opening->byte_start;
        size_t line = opening->line;
        size_t column = opening->column;
        uint32_t identifier;

        ++parser->pos;
        identifier = parse_bp(parser, 1);
        if (identifier == REAPER_AST_NO_NODE) {
            return identifier;
        }

        if (!token_is(parser, ")")) {
            set_error(parser, "expected ')' to close expression");
            return REAPER_AST_NO_NODE;
        }

        token = peek(parser);
        parser->ast->items[identifier].byte_start = byte_start;
        parser->ast->items[identifier].byte_end = token->byte_end;
        parser->ast->items[identifier].line = line;
        parser->ast->items[identifier].column = column;
        ++parser->pos;
        return identifier;
    }

    if (token->kind == REAPER_TOK_CATALOG_OPERATOR) {
        set_error(
            parser,
            "catalogue operator is reserved; executable semantics are not registered"
        );
        return REAPER_AST_NO_NODE;
    }

    if (token->kind == REAPER_TOK_NUMBER) {
        kind = strchr(token->text, '.') != NULL
            ? REAPER_AST_DECIMAL
            : REAPER_AST_INTEGER;
    } else if (token->kind == REAPER_TOK_STRING) {
        kind = REAPER_AST_STRING;
    } else if (token->kind == REAPER_TOK_IDENTIFIER) {
        kind = REAPER_AST_IDENTIFIER;
    } else if (token->kind == REAPER_TOK_KEYWORD &&
               (strcmp(reaper_token_canonical_text(token), "true") == 0 ||
                strcmp(reaper_token_canonical_text(token), "false") == 0)) {
        kind = REAPER_AST_BOOLEAN;
    } else if (token->kind == REAPER_TOK_KEYWORD &&
               strcmp(reaper_token_canonical_text(token), "nothing") == 0) {
        kind = REAPER_AST_NULL;
    } else {
        set_error(
            parser,
            "expected a literal, identifier, or parenthesized expression"
        );
        return REAPER_AST_NO_NODE;
    }

    {
        uint32_t identifier = add_node(
            parser,
            kind,
            token->text,
            REAPER_AST_NO_NODE,
            REAPER_AST_NO_NODE,
            token->line,
            token->column,
            token->byte_start,
            token->byte_end
        );

        if (identifier == REAPER_AST_NO_NODE) {
            set_error(parser, "out of memory building AST");
            return identifier;
        }

        ++parser->pos;
        return identifier;
    }
}

static uint32_t parse_bp(Parser *parser, int min_binding_power)
{
    uint32_t left;

    if (++parser->depth > REAPER_PARSE_MAX_DEPTH) {
        --parser->depth;
        set_error(parser, "expression nesting limit exceeded");
        return REAPER_AST_NO_NODE;
    }

    left = parse_primary(parser);
    if (left == REAPER_AST_NO_NODE) {
        --parser->depth;
        return left;
    }

    for (;;) {
        const ReaperToken *operation = peek(parser);
        const char *name;
        size_t line;
        size_t column;
        int binding_power;
        int next_binding_power;
        uint32_t right;
        uint32_t combined;

        if (operation == NULL) {
            break;
        }
        if (operation->kind == REAPER_TOK_CATALOG_OPERATOR) {
            set_error(
                parser,
                "catalogue operator is reserved; executable semantics are not registered"
            );
            --parser->depth;
            return REAPER_AST_NO_NODE;
        }

        /* Do not infer data flow from bitwise OR; :: is the canonical flow operator. */
        if (strcmp(operation->text, "|") == 0 &&
            parser->pos + 1u < parser->tokens->length &&
            strcmp(parser->tokens->items[parser->pos + 1u].text, ">") == 0) {
            break;
        }

        if (parser->expressive_v2 &&
            (strcmp(operation->text, "..") == 0 ||
             strcmp(operation->text, "..<") == 0 ||
             strcmp(operation->text, "..=") == 0) &&
            parser->ast->items[left].kind == REAPER_AST_BINARY &&
            (strcmp(parser->ast->items[left].text, "..") == 0 ||
             strcmp(parser->ast->items[left].text, "..<") == 0 ||
             strcmp(parser->ast->items[left].text, "..=") == 0)) {
            set_error(parser, "range operators cannot be chained; bind the intermediate range");
            --parser->depth;
            return REAPER_AST_NO_NODE;
        }

        binding_power = precedence(operation->text, parser->expressive_v2);
        if (binding_power < min_binding_power || binding_power == 0) {
            break;
        }

        name = operation->text;
        line = operation->line;
        column = operation->column;
        ++parser->pos;

        {
            const int right_associative =
                strcmp(name, "**") == 0 ||
                strcmp(name, "=+") == 0 ||
                strcmp(name, "=$=") == 0 ||
                (parser->expressive_v2 && strcmp(name, "??") == 0);
            next_binding_power = binding_power +
                (right_associative ? 0 : 1);
        }
        right = parse_bp(parser, next_binding_power);
        if (right == REAPER_AST_NO_NODE) {
            --parser->depth;
            return right;
        }

        combined = add_node(
            parser,
            REAPER_AST_BINARY,
            name,
            left,
            right,
            line,
            column,
            parser->ast->items[left].byte_start,
            parser->ast->items[right].byte_end
        );
        if (combined == REAPER_AST_NO_NODE) {
            set_error(parser, "out of memory building AST");
            --parser->depth;
            return combined;
        }

        left = combined;
    }

    --parser->depth;
    return left;
}

static int parse_expression_internal(
    const ReaperTokenArray *tokens,
    uint32_t source_id,
    ReaperArena *arena,
    ReaperAst *out,
    ReaperParseError *error,
    int expressive_v2)
{
    ReaperArenaMark arena_mark;
    Parser parser;

    (void)source_id;

    if (out == NULL || tokens == NULL || tokens->items == NULL ||
        tokens->length == 0u) {
        clear_ast(out);
        set_external_error(error, "tokens and output are required");
        return 0;
    }

    if (arena != NULL) {
        ReaperMemoryStatus status = reaper_arena_mark(arena, &arena_mark);
        if (status != REAPER_MEMORY_OK) {
            clear_ast(out);
            set_external_error(error, reaper_memory_status_string(status));
            return 0;
        }
    }

    clear_ast(out);
    out->source_bytes = tokens->items[tokens->length - 1u].byte_end;
    if (error != NULL) {
        memset(error, 0, sizeof(*error));
    }

    parser.tokens = tokens;
    parser.pos = 0u;
    parser.depth = 0u;
    parser.ast = out;
    parser.error = error;
    parser.arena = arena;
    parser.expressive_v2 = expressive_v2;

    out->root = parse_bp(&parser, 1);
    if (out->root == REAPER_AST_NO_NODE) {
        if (arena != NULL) {
            (void)reaper_arena_rewind(arena, arena_mark, 0);
            clear_ast(out);
        } else {
            reaper_ast_free(out);
        }
        return 0;
    }

    while (parser.pos < tokens->length &&
           tokens->items[parser.pos].kind == REAPER_TOK_NEWLINE) {
        ++parser.pos;
    }

    if (parser.pos >= tokens->length ||
        tokens->items[parser.pos].kind != REAPER_TOK_EOF) {
        set_error(&parser, "unexpected token after expression");
        if (arena != NULL) {
            (void)reaper_arena_rewind(arena, arena_mark, 0);
            clear_ast(out);
        } else {
            reaper_ast_free(out);
        }
        return 0;
    }

    return 1;
}

int reaper_parse_expression_with_source(
    const ReaperTokenArray *tokens,
    uint32_t source_id,
    ReaperAst *out,
    ReaperParseError *error)
{
    return parse_expression_internal(tokens, source_id, NULL, out, error, 0);
}

int reaper_parse_expression(
    const ReaperTokenArray *tokens,
    ReaperAst *out,
    ReaperParseError *error)
{
    return reaper_parse_expression_with_source(tokens, 0u, out, error);
}

int reaper_parse_expression_expressive_v2(
    const ReaperTokenArray *tokens,
    ReaperAst *out,
    ReaperParseError *error)
{
    return parse_expression_internal(tokens, 0u, NULL, out, error, 1);
}

int reaper_parse_expression_in_arena(
    const ReaperTokenArray *tokens,
    ReaperArena *arena,
    ReaperAst *out,
    ReaperParseError *error)
{
    if (arena == NULL) {
        clear_ast(out);
        set_external_error(error, "a valid memory arena is required");
        return 0;
    }

    return parse_expression_internal(tokens, 0u, arena, out, error, 0);
}

void reaper_ast_free(ReaperAst *ast)
{
    if (ast == NULL) {
        return;
    }

    for (size_t index = 0u; index < ast->length; ++index) {
        free(ast->items[index].text);
    }
    free(ast->items);
    clear_ast(ast);
}

const char *reaper_ast_kind_name(ReaperAstKind kind)
{
    switch (kind) {
    case REAPER_AST_INTEGER: return "integer";
    case REAPER_AST_DECIMAL: return "decimal";
    case REAPER_AST_STRING: return "string";
    case REAPER_AST_BOOLEAN: return "boolean";
    case REAPER_AST_NULL: return "null";
    case REAPER_AST_IDENTIFIER: return "identifier";
    case REAPER_AST_UNARY: return "unary";
    case REAPER_AST_BINARY: return "binary";
    default: return "invalid";
    }
}
