#ifndef REAPER_INTENT_H
#define REAPER_INTENT_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define REAPER_INTENT_ABI_VERSION UINT32_C(1)
#define REAPER_INTENT_MAX_DIMENSIONS 64u
#define REAPER_INTENT_MAX_RECORDS 65536u
#define REAPER_INTENT_MAX_COMBINATIONS 65536u
#define REAPER_INTENT_MAX_TEXT_BYTES 1048576u
#define REAPER_INTENT_MAX_NAMES 4096u
typedef enum { REAPER_INTENT_VALUE_NULL=0, REAPER_INTENT_VALUE_BOOL, REAPER_INTENT_VALUE_I64, REAPER_INTENT_VALUE_TEXT } ReaperIntentValueKind;
typedef struct { ReaperIntentValueKind kind; union { int boolean; int64_t i64; struct { const char *data; size_t length; } text; } as; } ReaperIntentValue;
typedef enum { REAPER_INTENT_GET_FOUND=0, REAPER_INTENT_GET_MISSING, REAPER_INTENT_GET_EXPLICIT_NULL, REAPER_INTENT_GET_INVALID } ReaperIntentGetStatus;
typedef struct { ReaperIntentGetStatus status; size_t source_index; ReaperIntentValue value; } ReaperIntentGetResult;
typedef enum { REAPER_INTENT_STREAM_STEM=1, REAPER_INTENT_STREAM_STEAM=2, REAPER_INTENT_STREAM_STREAM=3, REAPER_INTENT_STREAM_INITIATIVE=4 } ReaperIntentStreamKind;
typedef struct { ReaperIntentStreamKind kind; const char *key; ReaperIntentValue value; uint32_t source_order; } ReaperIntentRecord;
typedef struct { const ReaperIntentValue *items; size_t count; } ReaperIntentDimension;
typedef struct { size_t tuple_count; size_t dimension_count; } ReaperIntentDecartResult;
typedef struct { const char *const *items; size_t count; } ReaperIntentNameSet;
typedef struct { const char **items; size_t capacity; } ReaperIntentNameBuffer;
typedef struct { int complete; size_t missing_operation_count; size_t missing_include_count; } ReaperIntentCompleteness;
typedef enum { REAPER_INTENT_EFFECT_IO=1u<<0, REAPER_INTENT_EFFECT_STATE=1u<<1, REAPER_INTENT_EFFECT_ALLOCATE=1u<<2, REAPER_INTENT_EFFECT_PROCESS=1u<<3, REAPER_INTENT_EFFECT_NETWORK=1u<<4, REAPER_INTENT_EFFECT_DEVICE=1u<<5, REAPER_INTENT_EFFECT_CLOCK=1u<<6, REAPER_INTENT_EFFECT_PANIC=1u<<7 } ReaperIntentEffect;
#define REAPER_INTENT_EFFECT_ALL UINT32_C(0xff)
typedef enum { REAPER_INTENT_NULL_EXPLICIT=1 } ReaperIntentNullPolicy;
typedef struct { uint32_t abi_version; size_t maximum_dimensions; size_t maximum_combinations; uint32_t permitted_effects; ReaperIntentNullPolicy null_policy; int deterministic_order; int transactional_output; } ReaperIntentFramework;
typedef enum { REAPER_INTENT_ERROR_NONE=0, REAPER_INTENT_ERROR_INVALID_ARGUMENT, REAPER_INTENT_ERROR_INVALID_VALUE, REAPER_INTENT_ERROR_INVALID_RECORD, REAPER_INTENT_ERROR_LIMIT, REAPER_INTENT_ERROR_BUFFER_TOO_SMALL, REAPER_INTENT_ERROR_INVALID_NAME, REAPER_INTENT_ERROR_UNKNOWN_EFFECT } ReaperIntentErrorCode;
typedef struct { ReaperIntentErrorCode code; size_t item_index; char message[160]; } ReaperIntentError;
int reaper_intent_get_at(const ReaperIntentValue *,size_t,size_t,ReaperIntentGetResult *,ReaperIntentError *);
int reaper_intent_select_kind(ReaperIntentStreamKind,const ReaperIntentRecord *,size_t,ReaperIntentRecord *,size_t,size_t *,ReaperIntentError *);
int reaper_intent_get_stem(const ReaperIntentRecord *,size_t,ReaperIntentRecord *,size_t,size_t *,ReaperIntentError *);
int reaper_intent_get_steam(const ReaperIntentRecord *,size_t,ReaperIntentRecord *,size_t,size_t *,ReaperIntentError *);
int reaper_intent_get_stream(const ReaperIntentRecord *,size_t,ReaperIntentRecord *,size_t,size_t *,ReaperIntentError *);
int reaper_intent_get_initiative(const ReaperIntentRecord *,size_t,ReaperIntentRecord *,size_t,size_t *,ReaperIntentError *);
/* Input dimension storage must not overlap the caller-owned output buffer. */
int reaper_intent_decart_l(const ReaperIntentDimension *,size_t,size_t,ReaperIntentValue *,size_t,ReaperIntentDecartResult *,ReaperIntentError *);
int reaper_intent_complete_all(ReaperIntentNameSet,ReaperIntentNameSet,ReaperIntentNameSet,ReaperIntentNameSet,ReaperIntentNameBuffer,ReaperIntentNameBuffer,ReaperIntentCompleteness *,ReaperIntentError *);
int reaper_intent_method_example(const ReaperIntentValue *,const ReaperIntentValue *,int *,ReaperIntentError *);
int reaper_intent_function_sanctuary(uint32_t,int *,ReaperIntentError *);
int reaper_intent_framework_create(size_t,ReaperIntentFramework *,ReaperIntentError *);
#ifdef __cplusplus
}
#endif
#endif
