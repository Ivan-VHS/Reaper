#ifndef REAPER_VHS_AGENT_HOST_H
#define REAPER_VHS_AGENT_HOST_H

#ifdef _WIN32
#  if defined(REAPER_VHS_AGENT_HOST_BUILD)
#    define REAPER_VHS_AGENT_API __declspec(dllexport)
#  else
#    define REAPER_VHS_AGENT_API __declspec(dllimport)
#  endif
#else
#  define REAPER_VHS_AGENT_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Trusted host boundary for the Reaper-native Code Helper.
 * The endpoint is fixed to api.openai.com over verified HTTPS.
 * OPENAI_API_KEY is read from the process environment and is never returned.
 */
REAPER_VHS_AGENT_API int reaper_vhs_agent_responses_create(
    const char *model,
    const char *instructions,
    const char *input,
    const char *previous_response_id
);

REAPER_VHS_AGENT_API const char *reaper_vhs_agent_last_response_id(void);
REAPER_VHS_AGENT_API const char *reaper_vhs_agent_last_output_text(void);
REAPER_VHS_AGENT_API const char *reaper_vhs_agent_last_error(void);
REAPER_VHS_AGENT_API int reaper_vhs_agent_last_http_status(void);
REAPER_VHS_AGENT_API unsigned long long reaper_vhs_agent_last_elapsed_ms(void);
REAPER_VHS_AGENT_API unsigned long long reaper_vhs_agent_epoch_seconds(void);

/* Atomic text replacement for a path relative to an explicit workspace root. */
REAPER_VHS_AGENT_API int reaper_vhs_agent_write_text_under(
    const char *workspace_root,
    const char *relative_path,
    const char *content
);

#ifdef REAPER_HELPER_TESTING
REAPER_VHS_AGENT_API int reaper_vhs_agent_test_parse_response(const char *json);
#endif

#ifdef __cplusplus
}
#endif
#endif
