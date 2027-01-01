#ifndef REAPER_LEXER_H
#define REAPER_LEXER_H

#include <stddef.h>

#define REAPER_MAX_SOURCE_BYTES (16u * 1024u * 1024u)
#define REAPER_MAX_TOKENS 262144u

#ifdef __cplusplus
extern "C" {
#endif
typedef enum {
    REAPER_LEX_PROFILE_MOST_RU = 1,
    REAPER_LEX_PROFILE_KA = 2,
    REAPER_LEX_PROFILE_LEGACY_UNION = 3
} ReaperLexProfile;
typedef enum { REAPER_TOK_EOF=0, REAPER_TOK_NEWLINE, REAPER_TOK_IDENTIFIER, REAPER_TOK_KEYWORD, REAPER_TOK_NUMBER, REAPER_TOK_STRING, REAPER_TOK_OPERATOR, REAPER_TOK_CATALOG_OPERATOR, REAPER_TOK_PUNCTUATION } ReaperTokenKind;
typedef struct {
    ReaperTokenKind kind;
    char *text;
    size_t line;
    size_t column;
    size_t byte_start;
    size_t byte_end;
} ReaperToken;
typedef struct { ReaperToken *items; size_t length; size_t capacity; } ReaperTokenArray;
typedef struct {
    char message[256];
    size_t line;
    size_t column;
    char code[16];
} ReaperLexError;
int reaper_lex(const char *source, ReaperTokenArray *out, ReaperLexError *error);
/* Opt-in lexical surface for Reaper expressive syntax v2 (.rpr2). */
int reaper_lex_expressive_v2(
    const char *source, ReaperTokenArray *out, ReaperLexError *error
);
/* Select one strict source profile; aliases from another surface remain identifiers. */
int reaper_lex_with_profile(const char *source, ReaperLexProfile profile,
                            ReaperTokenArray *out, ReaperLexError *error);
/* Resolve .most, .ka or legacy .rpr before native lexing. */
int reaper_lex_for_extension(const char *source, const char *extension,
                             ReaperTokenArray *out, ReaperLexError *error);
void reaper_tokens_free(ReaperTokenArray *tokens);
const char *reaper_token_kind_name(ReaperTokenKind kind);
/* Return the canonical REAPER spelling for an alias token; preserve ordinary source text. */
const char *reaper_token_canonical_text(const ReaperToken *token);

typedef enum {
    REAPER_MOOD_NONE = 0,
    REAPER_MOOD_INTENSITY,
    REAPER_MOOD_POSITIVE,
    REAPER_MOOD_NEGATIVE,
    REAPER_MOOD_COMPOUND
} ReaperMoodModifierFamily;

/* Exact, case-sensitive lookup; modifiers remain ordinary source identifiers. */
ReaperMoodModifierFamily reaper_mood_modifier_family(const char *word);
#ifdef __cplusplus
}
#endif

#endif
