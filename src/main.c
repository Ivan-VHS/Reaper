#include "reaper/ast.h"
#include "reaper/capability_suite.h"
#include "reaper/system_runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REAPER_VERSION "0.2.0-dev"

static char *read_file(const char *path) {
    FILE *f=fopen(path,"rb"); if(!f)return NULL;
    if(fseek(f,0,SEEK_END)!=0){fclose(f);return NULL;}
    long n=ftell(f); if(n<0||fseek(f,0,SEEK_SET)!=0){fclose(f);return NULL;}
    char *b=malloc((size_t)n+1U); if(!b){fclose(f);return NULL;}
    size_t got=fread(b,1U,(size_t)n,f);
    if(got!=(size_t)n||ferror(f)){free(b);fclose(f);return NULL;}
    b[got]='\0'; fclose(f); return b;
}
static void usage(FILE *f) {
    fprintf(f,"Reaper %s — native C17 development runtime\n"
      "Usage: reaper-c [--version] [--evolution-status] [--tokens|--ast-json] <source.rpr>\n"
      "       reaper-c [--capabilities|--capability MODULE]\n"
      "       reaper-c [--system-capabilities|--system-capability OPERATION]\n"
      "  --version           Show native runtime version\n"
      "  --evolution-status  Show native evolution gates and safety boundary\n"
      "  --tokens            Print lexical tokens\n"
      "  --ast-json          Parse one expression and print deterministic AST JSON\n"
      "  --capabilities      List the native capability registry\n"
      "  --capability NAME   Inspect one native capability module\n"
      "  --system-capabilities List system operations 111–130\n"
      "  --system-capability NAME Inspect one system operation contract\n",REAPER_VERSION);
}
int main(int argc,char **argv) {
    int dump=0,ast_json=0,catalog_dump=0,capability_dump=0,system_dump=0; const char *catalog_lookup=NULL; const char *capability_lookup=NULL; const char *system_lookup=NULL; const char *path=NULL;
    for(int i=1;i<argc;++i) {
        if(strcmp(argv[i],"--version")==0){puts("Reaper " REAPER_VERSION " (C17 native core)");return 0;}
        if(strcmp(argv[i],"--evolution-status")==0){reaper_evolution_print_status();return 0;}
        if(strcmp(argv[i],"--tokens")==0){dump=1;continue;}
        if(strcmp(argv[i],"--ast-json")==0){ast_json=1;continue;}
        if(strcmp(argv[i],"--catalog")==0){catalog_dump=1;continue;}
        if(strcmp(argv[i],"--capabilities")==0){capability_dump=1;continue;}
        if(strcmp(argv[i],"--capability")==0){if(i+1>=argc){usage(stderr);return 2;}capability_lookup=argv[++i];continue;}
        if(strcmp(argv[i],"--system-capabilities")==0){system_dump=1;continue;}
        if(strcmp(argv[i],"--system-capability")==0){if(i+1>=argc){usage(stderr);return 2;}system_lookup=argv[++i];continue;}
        if(strcmp(argv[i],"--catalog-token")==0){if(i+1>=argc){usage(stderr);return 2;}catalog_lookup=argv[++i];continue;}
        if(argv[i][0]=='-'||(dump&&ast_json)){usage(stderr);return 2;}
        if(path){usage(stderr);return 2;} path=argv[i];
    }
    if(system_dump||system_lookup){
        if(path||dump||ast_json||catalog_dump||catalog_lookup||capability_dump||
           capability_lookup||(system_dump&&system_lookup)){usage(stderr);return 2;}
        if(system_lookup){
            const ReaperSystemOperation *operation =
                reaper_system_operation_find(system_lookup);
            if(operation==NULL){
                fprintf(stderr,"reaper-c: unknown system operation %s\n",system_lookup);
                return 1;
            }
            printf("%s\t%s\t%s\n",operation->id,operation->subsystem,operation->operation);
            printf("  effects=0x%016llx adapter=0x%016llx profiles=0x%08x\n",
                   (unsigned long long)operation->required_effects,
                   (unsigned long long)operation->required_adapter,
                   operation->allowed_profiles);
            printf("  maturity=%s dispatchable=no\n",
                   operation->maturity==REAPER_SYSTEM_MATURITY_VALIDATORS_AVAILABLE
                       ? "validators-available" : "contract-only");
            printf("  %s\n",operation->boundary);
            return 0;
        }
        for(size_t i=0U;i<reaper_system_operation_count();++i){
            const ReaperSystemOperation *operation=reaper_system_operation_at(i);
            printf("%s\t%s\t%s\t%s\n",operation->id,operation->subsystem,
                   operation->operation,
                   operation->maturity==REAPER_SYSTEM_MATURITY_VALIDATORS_AVAILABLE
                       ? "validators-available" : "contract-only");
        }
        return 0;
    }
    if(capability_dump||capability_lookup){
        if(path||dump||ast_json||catalog_dump||catalog_lookup||
           (capability_dump&&capability_lookup)){usage(stderr);return 2;}
        if(capability_lookup){
            const ReaperCapabilityModule *module =
                reaper_capability_module_find(capability_lookup);
            if (module == NULL) {
                fprintf(stderr, "reaper-c: unknown capability module %s\n", capability_lookup);
                return 1;
            }

            printf("%s\t%s\t%s\t%zu operations\n",
                module->id, module->name, module->domain, module->function_count);
            for (size_t i = 0U; i < module->function_count; ++i) {
                const ReaperCapabilityFunction *function = &module->functions[i];
                if (function->min_arity == function->max_arity) {
                    printf("  %s\t%zu args\t%s\n",
                        function->name, function->min_arity, function->description);
                } else {
                    printf("  %s\t%zu..%zu args\t%s\n",
                        function->name, function->min_arity,
                        function->max_arity, function->description);
                }
            }
            return 0;
        }

        for (size_t i = 0U; i < reaper_capability_module_count(); ++i) {
            const ReaperCapabilityModule *module = reaper_capability_module_at(i);
            printf("%s\t%s\t%s\t%zu operations\n",
                module->id, module->name, module->domain, module->function_count);
        }
        return 0;
    }

    if (dump_catalog || catalog_lookup != NULL) {
        if (source_path != NULL || dump_tokens || dump_ast || emit_assembly ||
            output_path != NULL || strcmp(target, "x86_64-sysv") != 0 ||
            (dump_catalog && catalog_lookup != NULL)) {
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
            printf("%03zu\t%s\t%s\t%s\n",
                entry->ordinal, entry->lexeme, entry->group, entry->name);
            return 0;
        }

        for (size_t i = 0U; i < reaper_token_catalog_count(); ++i) {
            const ReaperCatalogEntry *entry = reaper_token_catalog_at(i);
            printf("%03zu\t%s\t%s\t%s\n",
                entry->ordinal, entry->lexeme, entry->group, entry->name);
        }
        return 0;
    }

    if (source_path == NULL ||
        (dump_tokens && dump_ast) ||
        (emit_assembly && (dump_tokens || dump_ast)) ||
        (output_path != NULL && !emit_assembly) ||
        (!emit_assembly && strcmp(target, "x86_64-sysv") != 0)) {
        usage(stderr);
        return 2;
    }

    char *source = read_file(source_path);
    if (source == NULL) {
        fprintf(stderr, "reaper-c: cannot read %s\n", source_path);
        return 2;
    }

    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0U, 0U};
    if (!reaper_lex(source, &tokens, &lex_error)) {
        fprintf(stderr, "%s:%zu:%zu: lexer error: %s\n",
            source_path, lex_error.line, lex_error.column, lex_error.message);
        free(source);
        return 1;
    }

    int result = 0;
    if (dump_tokens) {
        for (size_t i = 0U; i < tokens.length; ++i) {
            printf("%zu:%zu %-12s %s\n",
                tokens.items[i].line, tokens.items[i].column,
                reaper_token_kind_name(tokens.items[i].kind),
                tokens.items[i].text);
        }
    } else if (dump_ast) {
        ReaperAst ast;
        ReaperParseError parse_error = {{0}, 0U, 0U};
        if (!reaper_parse_program(&tokens, &ast, &parse_error)) {
            fprintf(stderr, "%s:%zu:%zu: parser error: %s\n",
                source_path, parse_error.line, parse_error.column,
                parse_error.message);
            result = 1;
        } else {
            if (!reaper_ast_write_json(&ast, stdout)) {
                fprintf(stderr, "reaper-c: cannot serialize AST\n");
                result = 1;
            }
            reaper_ast_free(&ast);
        }
    } else if (emit_assembly) {
        FILE *output = stdout;
        if (output_path != NULL) {
            output = fopen(output_path, "wb");
            if (output == NULL) {
                fprintf(stderr, "reaper-c: cannot write %s\n", output_path);
                reaper_tokens_free(&tokens);
                free(source);
                return 2;
            }
        }

        result = emit_native_assembly(&tokens, source_path, output, target);
        if (output_path != NULL && fclose(output) != 0 && result == 0) {
            fprintf(stderr, "reaper-c: failed to finish %s\n", output_path);
            result = 1;
        }
    } else {
        printf("Reaper native lexer: %s — %zu tokens; parser/runtime migration is in progress.\n",
            source_path, tokens.length - 1U);
    }

    reaper_tokens_free(&tokens);
    free(source);
    return result;
}
