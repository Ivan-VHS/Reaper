#include "reaper/lexer.h"
#include "reaper/ast.h"
#include "reaper/evolution.h"
#include "reaper/token_catalog.h"
#include "reaper/capability_suite.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REAPER_VERSION "0.3.0-dev"

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long n = ftell(f);
    if (n < 0 || fseek(f, 0, SEEK_SET) != 0) { fclose(f); return NULL; }
    if ((unsigned long)n > (unsigned long)(SIZE_MAX - 1u)) { fclose(f); return NULL; }
    char *buffer = (char *)malloc((size_t)n + 1u);
    if (!buffer) { fclose(f); return NULL; }
    size_t got = fread(buffer, 1u, (size_t)n, f);
    if (got != (size_t)n || ferror(f)) { free(buffer); fclose(f); return NULL; }
    buffer[got] = '\0';
    fclose(f);
    return buffer;
}

static void usage(FILE *f) {
    fprintf(f,"Reaper %s — native C17 development runtime\n"
      "Usage: reaper-c [--version] [--evolution-status] [--tokens|--ast-json] <source.rpr>\n"
      "       reaper-c [--capabilities|--capability MODULE]\n"
      "  --version           Show native runtime version\n"
      "  --evolution-status  Show native evolution gates and safety boundary\n"
      "  --tokens            Print lexical tokens\n"
      "  --ast-json          Parse one expression and print deterministic AST JSON\n"
      "  --capabilities      List the native capability registry\n"
      "  --capability NAME   Inspect one native capability module\n",REAPER_VERSION);
}
int main(int argc,char **argv) {
    int dump=0,ast_json=0,catalog_dump=0,capability_dump=0; const char *catalog_lookup=NULL; const char *capability_lookup=NULL; const char *path=NULL;
    for(int i=1;i<argc;++i) {
        if(strcmp(argv[i],"--version")==0){puts("Reaper " REAPER_VERSION " (C17 native core)");return 0;}
        if(strcmp(argv[i],"--evolution-status")==0){reaper_evolution_print_status();return 0;}
        if(strcmp(argv[i],"--tokens")==0){dump=1;continue;}
        if(strcmp(argv[i],"--ast-json")==0){ast_json=1;continue;}
        if(strcmp(argv[i],"--catalog")==0){catalog_dump=1;continue;}
        if(strcmp(argv[i],"--capabilities")==0){capability_dump=1;continue;}
        if(strcmp(argv[i],"--capability")==0){if(i+1>=argc){usage(stderr);return 2;}capability_lookup=argv[++i];continue;}
        if(strcmp(argv[i],"--catalog-token")==0){if(i+1>=argc){usage(stderr);return 2;}catalog_lookup=argv[++i];continue;}
        if(argv[i][0]=='-'||(dump&&ast_json)){usage(stderr);return 2;}
        if(path){usage(stderr);return 2;} path=argv[i];
    }
    if(capability_dump||capability_lookup){
        if(path||dump||ast_json||catalog_dump||catalog_lookup||
           (capability_dump&&capability_lookup)){usage(stderr);return 2;}
        if(capability_lookup){
            const ReaperCapabilityModule *module =
                reaper_capability_module_find(capability_lookup);
            if(module==NULL){
                fprintf(stderr,"reaper-c: unknown capability module %s\n",capability_lookup);
                return 1;
            }
            printf("%s\t%s\t%s\t%zu operations\n",
                   module->id,module->name,module->domain,module->function_count);
            for(size_t i=0U;i<module->function_count;++i){
                const ReaperCapabilityFunction *function=&module->functions[i];
                if(function->min_arity==function->max_arity)
                    printf("  %s\t%zu args\t%s\n",function->name,
                           function->min_arity,function->description);
                else
                    printf("  %s\t%zu..%zu args\t%s\n",function->name,
                           function->min_arity,function->max_arity,function->description);
            }
            return 0;
        }
        for(size_t i=0U;i<reaper_capability_module_count();++i){
            const ReaperCapabilityModule *module=reaper_capability_module_at(i);
            printf("%s\t%s\t%s\t%zu operations\n",
                   module->id,module->name,module->domain,module->function_count);
        }
        return 0;
    }
    if(catalog_dump||catalog_lookup){
        if(path||dump||ast_json||(catalog_dump&&catalog_lookup)){usage(stderr);return 2;}
        if(!reaper_token_catalog_validate()){fprintf(stderr,"reaper-c: token catalogue integrity failure\\n");return 1;}
        if(catalog_lookup){
            const ReaperCatalogEntry *entry=reaper_token_catalog_lookup(catalog_lookup);
            if(!entry){fprintf(stderr,"reaper-c: unknown catalogue token %s\\n",catalog_lookup);return 1;}
            printf("%03zu\\t%s\\t%s\\t%s\\n",entry->ordinal,entry->lexeme,entry->group,entry->name);
            return 0;
        }
        if (strcmp(argv[i], "--evolution-status") == 0) {
            reaper_evolution_print_status();
            return 0;
        }
        if (strcmp(argv[i], "--tokens") == 0) { dump = 1; continue; }
        if (strcmp(argv[i], "--ast-json") == 0) { ast_json = 1; continue; }
        if (strcmp(argv[i], "--catalog") == 0) { catalog_dump = 1; continue; }
        if (strcmp(argv[i], "--run") == 0) { run_mode = 1; continue; }
        if (strcmp(argv[i], "--selfhood") == 0) { selfhood_dump = 1; continue; }
        if (strcmp(argv[i], "--eval") == 0) {
            if (i + 1 >= argc) { usage(stderr); return 2; }
            eval_expression = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "--selfhood-token") == 0) {
            if (i + 1 >= argc) { usage(stderr); return 2; }
            selfhood_lookup = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "--catalog-token") == 0) {
            if (i + 1 >= argc) { usage(stderr); return 2; }
            catalog_lookup = argv[++i];
            continue;
        }
        if (argv[i][0] == '-' || (dump && ast_json)) { usage(stderr); return 2; }
        if (path != NULL) { usage(stderr); return 2; }
        path = argv[i];
    }

    if (selfhood_dump || selfhood_lookup != NULL) {
        if (path || dump || ast_json || catalog_dump || catalog_lookup ||
            (selfhood_dump && selfhood_lookup != NULL) ||
            eval_expression != NULL || run_mode) {
            usage(stderr);
            return 2;
        }
        return print_selfhood(selfhood_lookup);
    }

    if (eval_expression != NULL) {
        if (path || run_mode || dump || ast_json || catalog_dump || catalog_lookup) {
            usage(stderr);
            return 2;
        }
        return run_expression(eval_expression, strlen(eval_expression), "<argument>");
    }

    if (catalog_dump || catalog_lookup != NULL) {
        if (path || dump || ast_json || (catalog_dump && catalog_lookup != NULL) ||
            run_mode) {
            usage(stderr);
            return 2;
        }
        if (!reaper_token_catalog_validate()) {
            fprintf(stderr, "reaper-c: token catalogue integrity failure\n");
            return 1;
        }
        if (catalog_lookup != NULL) {
            const ReaperCatalogEntry *entry = reaper_token_catalog_lookup(catalog_lookup);
            if (entry == NULL) {
                fprintf(stderr, "reaper-c: unknown catalogue token %s\n", catalog_lookup);
                return 1;
            }
            printf("%03zu\t%s\t%s\t%s\n", entry->ordinal, entry->lexeme,
                   entry->group, entry->name);
            return 0;
        }
        for (size_t i = 0u; i < reaper_token_catalog_count(); ++i) {
            const ReaperCatalogEntry *entry = reaper_token_catalog_at(i);
            printf("%03zu\t%s\t%s\t%s\n", entry->ordinal, entry->lexeme,
                   entry->group, entry->name);
        }
        return 0;
    }

    if (path == NULL || (dump && ast_json) || (run_mode && (dump || ast_json))) {
        usage(stderr);
        return 2;
    }
    char *source = read_file(path);
    if (source == NULL) {
        fprintf(stderr, "reaper-c: cannot read %s\n", path);
        return 2;
    }
    if (run_mode) {
        int result = run_expression(source, strlen(source), path);
        free(source);
        return result;
    }

    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};
    if (!reaper_lex(source, &tokens, &error)) {
        fprintf(stderr, "%s:%zu:%zu: lexer error: %s\n",
                path, error.line, error.column, error.message);
        free(source);
        return 1;
    }

    int result = 0;
    if (dump) {
        for (size_t i = 0u; i < tokens.length; ++i) {
            printf("%zu:%zu %-12s %s\n", tokens.items[i].line,
                   tokens.items[i].column,
                   reaper_token_kind_name(tokens.items[i].kind),
                   tokens.items[i].text);
        }
    } else if (ast_json) {
        ReaperAst ast;
        ReaperParseError parse_error = {{0}, 0u, 0u};
        if (!reaper_parse_expression(&tokens, &ast, &parse_error)) {
            fprintf(stderr, "%s:%zu:%zu: parser error: %s\n",
                    path, parse_error.line, parse_error.column, parse_error.message);
            result = 1;
        } else {
            if (!reaper_ast_write_json(&ast, stdout)) {
                fprintf(stderr, "reaper-c: cannot serialize AST\n");
                result = 1;
            }
            reaper_ast_free(&ast);
        }
    } else {
        printf("Reaper native lexer: %s — %zu tokens\n", path, tokens.length - 1u);
    }
    reaper_tokens_free(&tokens);
    free(source);
    return result;
}
