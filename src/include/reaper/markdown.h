#ifndef REAPER_MARKDOWN_H
#define REAPER_MARKDOWN_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define REAPER_MARKDOWN_ABI_V1 1u
#define REAPER_MARKDOWN_MAX_DOCUMENT_BYTES (64u * 1024u * 1024u)
#define REAPER_MARKDOWN_MAX_BLOCKS 1048576u
#define REAPER_MARKDOWN_FFI_ERROR UINT64_MAX

typedef enum reaper_markdown_status {
    REAPER_MARKDOWN_OK = 0,
    REAPER_MARKDOWN_END = 1,
    REAPER_MARKDOWN_E_ARGUMENT = 2,
    REAPER_MARKDOWN_E_LIMIT = 3,
    REAPER_MARKDOWN_E_UTF8 = 4,
    REAPER_MARKDOWN_E_NUL = 5,
    REAPER_MARKDOWN_E_CAPACITY = 6
} ReaperMarkdownStatus;

typedef enum reaper_markdown_block_kind {
    REAPER_MARKDOWN_BLOCK_BLANK = 0,
    REAPER_MARKDOWN_BLOCK_HEADING = 1,
    REAPER_MARKDOWN_BLOCK_FENCED_CODE = 2,
    REAPER_MARKDOWN_BLOCK_QUOTE = 3,
    REAPER_MARKDOWN_BLOCK_UNORDERED_LIST = 4,
    REAPER_MARKDOWN_BLOCK_ORDERED_LIST = 5,
    REAPER_MARKDOWN_BLOCK_TABLE = 6,
    REAPER_MARKDOWN_BLOCK_THEMATIC_BREAK = 7,
    REAPER_MARKDOWN_BLOCK_REFERENCE = 8,
    REAPER_MARKDOWN_BLOCK_HTML = 9,
    REAPER_MARKDOWN_BLOCK_PARAGRAPH = 10
} ReaperMarkdownBlockKind;

typedef struct reaper_markdown_document {
    const char *source;
    size_t byte_length;
    size_t codepoint_count;
    size_t line_count;
    size_t cursor_byte;
    size_t cursor_line;
} ReaperMarkdownDocument;

typedef struct reaper_markdown_block {
    ReaperMarkdownBlockKind kind;
    size_t byte_start;
    size_t byte_end;
    size_t line_start;
    size_t line_count;
    unsigned heading_level;
} ReaperMarkdownBlock;

typedef struct reaper_markdown_error {
    ReaperMarkdownStatus code;
    size_t byte_offset;
    size_t line;
} ReaperMarkdownError;

ReaperMarkdownStatus reaper_markdown_open(const char *source, size_t byte_length,
    ReaperMarkdownDocument *out_document, ReaperMarkdownError *error);
ReaperMarkdownStatus reaper_markdown_next(ReaperMarkdownDocument *document,
    ReaperMarkdownBlock *out_block, ReaperMarkdownError *error);
ReaperMarkdownStatus reaper_markdown_copy_block(const ReaperMarkdownDocument *document,
    const ReaperMarkdownBlock *block, char *output, size_t output_capacity,
    size_t *output_bytes);
const char *reaper_markdown_block_kind_name(ReaperMarkdownBlockKind kind);
const char *reaper_markdown_status_name(ReaperMarkdownStatus status);

uint32_t reaper_markdown_abi_version_v1(void);
int reaper_markdown_is_valid_v1(const char *nul_terminated_source);
uint64_t reaper_markdown_codepoint_count_v1(const char *nul_terminated_source);
uint64_t reaper_markdown_line_count_v1(const char *nul_terminated_source);
uint64_t reaper_markdown_block_count_v1(const char *nul_terminated_source);
uint64_t reaper_markdown_heading_count_v1(const char *nul_terminated_source);
#ifdef __cplusplus
}
#endif
#endif
