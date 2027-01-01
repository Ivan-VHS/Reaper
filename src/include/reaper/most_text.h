#ifndef REAPER_MOST_TEXT_H
#define REAPER_MOST_TEXT_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define MOST_TEXT_MAX_BYTES 4096u
typedef enum { MOST_TEXT_OK=0, MOST_TEXT_E_ARGUMENT=1, MOST_TEXT_E_UTF8=2, MOST_TEXT_E_LIMIT=3, MOST_TEXT_E_CAPACITY=4, MOST_TEXT_E_NOT_FOUND=5 } MostTextStatus;
enum { MOST_TEXT_FOLD_YO=1u<<0, MOST_TEXT_FOLD_ASCII_CASE=1u<<1 };
typedef enum { MOST_PLURAL_ONE=0, MOST_PLURAL_FEW=1, MOST_PLURAL_MANY=2, MOST_PLURAL_OTHER=3 } MostPluralCategory;
typedef struct { const char *alias; const char *canonical_id; } MostAliasEntry;
MostTextStatus most_text_validate_utf8(const char *text,size_t byte_count,size_t *codepoint_count);
MostTextStatus most_text_normalize(const char *source,size_t source_bytes,unsigned flags,char *output,size_t output_capacity,size_t *output_bytes);
MostTextStatus most_alias_resolve(const char *source,size_t source_bytes,unsigned flags,const MostAliasEntry *entries,size_t entry_count,const char **canonical_id);
/* Repairs a Latin-QWERTY-to-Russian layout typo only when the repaired word exactly
 * matches a registered alias. Original input remains untouched. */
MostTextStatus most_alias_resolve_layout(const char *source,size_t source_bytes,unsigned flags,const MostAliasEntry *entries,size_t entry_count,const char **canonical_id);
MostPluralCategory most_plural_ru_integer(uint64_t value);
MostTextStatus most_plural_format_ru(uint64_t count,const char *one,const char *few,const char *many,char *output,size_t output_capacity);
const char *most_text_status_name(MostTextStatus status);
#ifdef __cplusplus
}
#endif
#endif
