#ifndef REAPER_CHATGPT_HOST_H
#define REAPER_CHATGPT_HOST_H

#ifdef _WIN32
#  if defined(REAPER_CHATGPT_HOST_BUILD)
#    define REAPER_CHATGPT_API __declspec(dllexport)
#  else
#    define REAPER_CHATGPT_API __declspec(dllimport)
#  endif
#else
#  define REAPER_CHATGPT_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Frozen compatibility ABI for the checked-in compressed C17 host adapter.
 * The product and application identity is VHS Agent; the exported symbol
 * names below remain stable until the adapter source is migrated atomically.
 * The endpoint is fixed to api.openai.com over verified HTTPS.
 * OPENAI_API_KEY is read from the process environment and is never returned.
 */
REAPER_CHATGPT_API int reaper_chatgpt_responses_create(
    const char *model,
    const char *instructions,
    const char *input,
    const char *previous_response_id
);

REAPER_CHATGPT_API const char *reaper_chatgpt_last_response_id(void);
REAPER_CHATGPT_API const char *reaper_chatgpt_last_output_text(void);
REAPER_CHATGPT_API const char *reaper_chatgpt_last_error(void);
REAPER_CHATGPT_API int reaper_chatgpt_last_http_status(void);
REAPER_CHATGPT_API unsigned long long reaper_chatgpt_last_elapsed_ms(void);
REAPER_CHATGPT_API unsigned long long reaper_chatgpt_epoch_seconds(void);

REAPER_CHATGPT_API int reaper_chatgpt_write_text_under(
    const char *workspace_root,
    const char *relative_path,
    const char *content
);

#ifdef REAPER_HELPER_TESTING
REAPER_CHATGPT_API int reaper_chatgpt_test_parse_response(const char *json);
#endif

#ifdef __cplusplus
}
#endif
#endif
