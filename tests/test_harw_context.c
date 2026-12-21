#include "reaper/harw_context.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int process(ReaperHarwContext *context, const char *kind,
                   const char *schema_id, uint32_t epoch,
                   const char *payload, ReaperHarwValueError *error)
{
    ReaperHarwRecord record;
    memset(&record, 0, sizeof record);
    record.sequence = 1u;
    (void)snprintf(record.kind, sizeof record.kind, "%s", kind);
    (void)snprintf(record.schema, sizeof record.schema, "%s",
                   schema_id == NULL ? "-" : schema_id);
    record.context_epoch = epoch;
    return reaper_harw_context_process_record(
        context, &record, payload, strlen(payload), error);
}

static void dictionary_schema_event_flow_test(void)
{
    ReaperHarwContext context;
    ReaperHarwValueError error;
    reaper_harw_context_init(&context);

    static const char dictionary[] =
        "{entries:[{id:17,value:\"device\"},{id:18,value:\"sensor\"}]}";
    assert(process(&context, "dict", "-", 1u, dictionary, &error));
    assert(context.epoch == 1u);
    assert(context.dictionary.length == 2u);

    static const char schema_v1[] =
        "{id:\"device.event\",version:1,allow_unknown_fields:false,"
        "fields:[{name:\"device\",type:\"string\",required:true},"
        "{name:\"state\",type:\"string\",required:false}]}";
    assert(process(&context, "schema", "-", 2u, schema_v1, &error));
    assert(context.epoch == 2u);
    assert(context.dictionary.epoch == 2u);
    const ReaperHarwSchema *schema =
        reaper_harw_context_find_schema(&context, "device.event");
    assert(schema != NULL && schema->version == 1u);

    static const char event[] = "{$17:$18}";
    assert(process(&context, "event", "device.event", 2u, event, &error));

    static const char missing_required[] = "{state:\"online\"}";
    assert(!process(&context, "event", "device.event", 2u,
                    missing_required, &error));
    assert(strstr(error.message, "required") != NULL);

    static const char schema_v2[] =
        "{id:\"device.event\",version:2,allow_unknown_fields:false,"
        "fields:[{name:\"device\",type:\"string\",required:true},"
        "{name:\"state\",type:\"string\",required:false},"
        "{name:\"firmware\",type:\"string\",required:false}]}";
    assert(process(&context, "schema", "-", 3u, schema_v2, &error));
    schema = reaper_harw_context_find_schema(&context, "device.event");
    assert(schema != NULL && schema->version == 2u);
    assert(context.epoch == 3u);

    assert(!process(&context, "event", "device.event", 2u, event, &error));
    assert(strstr(error.message, "epoch") != NULL);

    reaper_harw_context_free(&context);
}

static void dictionary_update_is_transactional_test(void)
{
    ReaperHarwContext context;
    ReaperHarwValueError error;
    reaper_harw_context_init(&context);

    static const char initial[] =
        "{entries:[{id:17,value:\"device\"}]}";
    assert(process(&context, "dict", "-", 1u, initial, &error));
    assert(context.dictionary.length == 1u);
    assert(context.epoch == 1u);

    static const char duplicate[] =
        "{entries:[{id:20,value:\"new\"},{id:17,value:\"redefined\"}]}";
    assert(!process(&context, "dict", "-", 2u, duplicate, &error));
    assert(context.dictionary.length == 1u);
    assert(context.dictionary.epoch == 1u);
    assert(context.epoch == 1u);

    reaper_harw_context_free(&context);
}

static void schema_evolution_is_transactional_test(void)
{
    ReaperHarwContext context;
    ReaperHarwValueError error;
    reaper_harw_context_init(&context);

    static const char schema_v1[] =
        "{id:\"sample\",version:1,fields:["
        "{name:\"value\",type:\"number\",required:true}]}";
    assert(process(&context, "schema", "-", 1u, schema_v1, &error));

    static const char breaking_schema[] =
        "{id:\"sample\",version:2,fields:["
        "{name:\"value\",type:\"number\",required:true},"
        "{name:\"new_required\",type:\"boolean\",required:true}]}";
    assert(!process(&context, "schema", "-", 2u, breaking_schema, &error));
    assert(context.epoch == 1u);
    const ReaperHarwSchema *schema =
        reaper_harw_context_find_schema(&context, "sample");
    assert(schema != NULL && schema->version == 1u);

    static const char malformed_schema[] =
        "{id:\"other\",version:1,fields:["
        "{name:\"value\",type:\"unknown\",required:true}]}";
    assert(!process(&context, "schema", "-", 2u, malformed_schema, &error));
    assert(context.epoch == 1u);
    assert(reaper_harw_context_find_schema(&context, "other") == NULL);

    reaper_harw_context_free(&context);
}


static void schema_registry_grows_past_legacy_limit_test(void)
{
    ReaperHarwContext context;
    ReaperHarwValueError error;
    reaper_harw_context_init(&context);

    char payload[256];
    char schema_id[64];
    for (uint32_t index = 0u; index < 300u; ++index) {
        (void)snprintf(payload, sizeof payload,
                       "{id:\"schema-%u\",version:1,fields:["
                       "{name:\"value\",type:\"number\",required:true}]}",
                       (unsigned)index);
        assert(process(&context, "schema", "-", index + 1u, payload, &error));
    }
    assert(context.schema_count == 300u);

    for (uint32_t index = 0u; index < 300u; ++index) {
        (void)snprintf(schema_id, sizeof schema_id, "schema-%u", (unsigned)index);
        assert(reaper_harw_context_find_schema(&context, schema_id) != NULL);
    }
    reaper_harw_context_free(&context);
}

static void unknown_schema_is_rejected_test(void)
{
    ReaperHarwContext context;
    ReaperHarwValueError error;
    reaper_harw_context_init(&context);
    static const char body[] = "{value:1}";
    assert(!process(&context, "event", "missing.schema", 0u, body, &error));
    assert(strstr(error.message, "unavailable schema") != NULL);
    reaper_harw_context_free(&context);
}

int main(void)
{
    dictionary_schema_event_flow_test();
    dictionary_update_is_transactional_test();
    schema_evolution_is_transactional_test();
    unknown_schema_is_rejected_test();
    schema_registry_grows_past_legacy_limit_test();
    puts("native HARW context tests: 5 groups passed");
    return 0;
}
