#include "reaper/harw_value.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_value(const char *source, ReaperHarwValue *value,
                       ReaperHarwValueError *error)
{
    return reaper_harw_value_parse(source, strlen(source), value, error);
}

static char *read_stream(FILE *stream)
{
    assert(fflush(stream) == 0);
    assert(fseek(stream, 0, SEEK_END) == 0);
    const long length = ftell(stream);
    assert(length >= 0);
    assert(fseek(stream, 0, SEEK_SET) == 0);
    char *text = (char *)malloc((size_t)length + 1u);
    assert(text != NULL);
    const size_t got = fread(text, 1u, (size_t)length, stream);
    assert(got == (size_t)length);
    text[got] = '\0';
    return text;
}

static void json_base_value_test(void)
{
    static const char source[] =
        "{\"large\":18446744073709551615,\"items\":[null,true,false,"
        "\"line\\nvalue\",-12.3400e+2],\"nested\":{\"x\":1}}";
    ReaperHarwValue value;
    ReaperHarwValueError error;
    assert(parse_value(source, &value, &error));
    assert(value.nodes[value.root].kind == REAPER_HARW_VALUE_OBJECT);
    assert(value.length == 10u);

    FILE *json = tmpfile();
    assert(json != NULL);
    assert(reaper_harw_value_write_json(&value, json));
    char *encoded = read_stream(json);
    assert(strstr(encoded, "\"large\":18446744073709551615") != NULL);
    assert(strstr(encoded, "\"items\"") != NULL);

    ReaperHarwValue roundtrip;
    assert(parse_value(encoded, &roundtrip, &error));
    assert(roundtrip.length == value.length);
    free(encoded);
    fclose(json);
    reaper_harw_value_free(&roundtrip);
    reaper_harw_value_free(&value);
}

static void typed_value_test(void)
{
    static const char source[] =
        "{cpu:f64(0.5),id:uuid(\"018f6f3b-8b3a-7a1c-9d7a-a72d57d2b612\"),"
        "seen:time(\"2026-12-02T12:00:00Z\"),age:duration(\"250ms\"),"
        "body:bytes(\"SGVsbG8\"),parent:ref(\"event-1042\"),"
        "dict:{$17:\"sample\",name:\"alias\"},lookup:$19,"
        "amount:dec(\"12.3400\"),minimum:i8(-12),"
        "maximum:u64(18446744073709551615)}";
    ReaperHarwValue value;
    ReaperHarwValueError error;
    assert(parse_value(source, &value, &error));
    assert(value.nodes[value.root].kind == REAPER_HARW_VALUE_OBJECT);

    size_t typed = 0u;
    size_t dictionary_refs = 0u;
    size_t dictionary_keys = 0u;
    for (size_t i = 0u; i < value.length; ++i) {
        if (value.nodes[i].kind == REAPER_HARW_VALUE_TYPED) ++typed;
        if (value.nodes[i].kind == REAPER_HARW_VALUE_DICTIONARY_REF)
            ++dictionary_refs;
        if (value.nodes[i].key_is_dictionary_ref != 0) ++dictionary_keys;
    }
    assert(typed == 9u);
    assert(dictionary_refs == 1u);
    assert(dictionary_keys == 1u);

    FILE *harw = tmpfile();
    assert(harw != NULL);
    assert(reaper_harw_value_write_harw(&value, harw));
    char *encoded = read_stream(harw);
    assert(strstr(encoded, "maximum:u64(18446744073709551615)") != NULL);
    assert(strstr(encoded, "dict:{$17:\"sample\",name:\"alias\"}") != NULL);

    ReaperHarwValue roundtrip;
    assert(parse_value(encoded, &roundtrip, &error));
    assert(roundtrip.length == value.length);
    free(encoded);
    fclose(harw);
    reaper_harw_value_free(&roundtrip);
    reaper_harw_value_free(&value);
}

static void canonical_key_order_test(void)
{
    static const char source[] = "{z:1,a:2,\"10\":3}";
    ReaperHarwValue value;
    ReaperHarwValueError error;
    assert(parse_value(source, &value, &error));
    FILE *output = tmpfile();
    assert(output != NULL);
    assert(reaper_harw_value_write_harw(&value, output));
    char *encoded = read_stream(output);
    assert(strcmp(encoded, "{\"10\":3,a:2,z:1}\n") == 0);
    free(encoded);
    fclose(output);
    reaper_harw_value_free(&value);
}

static void unicode_test(void)
{
    static const char source[] =
        "{\"nul\":\"\\u0000\",\"face\":\"\\uD83D\\uDE00\","
        "\"scalar\":\"\\u{1F642}\"}";
    ReaperHarwValue value;
    ReaperHarwValueError error;
    assert(parse_value(source, &value, &error));
    FILE *output = tmpfile();
    assert(output != NULL);
    assert(reaper_harw_value_write_harw(&value, output));
    char *encoded = read_stream(output);
    assert(strstr(encoded, "\\u0000") != NULL);
    assert(strstr(encoded, "😀") != NULL);
    free(encoded);
    fclose(output);
    reaper_harw_value_free(&value);
}

static void invalid_syntax_test(void)
{
    static const char *const invalid[] = {
        "{\"x\":1,\"x\":2}",
        "[1,]",
        "{\"x\":1,}",
        "01",
        "1.",
        "1e",
        "\"bad\\q\"",
        "\"\\uD800\"",
        "i8(128)",
        "u8(-1)",
        "bytes(\"a=\")",
        "uuid(\"not-a-uuid\")",
        "time(\"not-time\")",
        "time(\"2025-02-29T12:00:00Z\")",
        "time(\"2024-02-29T12:00:00+25:00\")",
        "duration(\"42fortnights\")",
        "unknown(1)",
        "$01",
        "$4294967296",
        "{$4294967296: 1}",
        "true false"
    };
    ReaperHarwValue value;
    ReaperHarwValueError error;
    for (size_t i = 0u; i < sizeof invalid / sizeof invalid[0]; ++i) {
        assert(!parse_value(invalid[i], &value, &error));
        assert(value.nodes == NULL);
        assert(error.message[0] != '\0');
    }
}

static void json_export_refusal_test(void)
{
    static const char source[] = "{id:ref(\"node-1\"),value:i32(7)}";
    ReaperHarwValue value;
    ReaperHarwValueError error;
    assert(parse_value(source, &value, &error));
    FILE *output = tmpfile();
    assert(output != NULL);
    assert(!reaper_harw_value_write_json(&value, output));
    assert(fseek(output, 0, SEEK_END) == 0);
    assert(ftell(output) == 0);
    fclose(output);
    reaper_harw_value_free(&value);

    static const char dictionary_key[] = "{$17:\"value\"}";
    assert(parse_value(dictionary_key, &value, &error));
    output = tmpfile();
    assert(output != NULL);
    assert(!reaper_harw_value_write_json(&value, output));
    assert(fseek(output, 0, SEEK_END) == 0);
    assert(ftell(output) == 0);
    fclose(output);
    reaper_harw_value_free(&value);
}

static void comments_and_bare_keys_test(void)
{
    static const char source[] =
        "# document comment\n"
        "{sample: 12, # field comment\n"
        " enabled: true}";
    ReaperHarwValue value;
    ReaperHarwValueError error;
    assert(parse_value(source, &value, &error));
    FILE *output = tmpfile();
    assert(output != NULL);
    assert(reaper_harw_value_write_harw(&value, output));
    char *encoded = read_stream(output);
    assert(strcmp(encoded, "{enabled:true,sample:12}\n") == 0);
    free(encoded);
    fclose(output);
    reaper_harw_value_free(&value);
}

static void resource_and_utf8_limits_test(void)
{
    ReaperHarwValue value;
    ReaperHarwValueError error;
    const unsigned char invalid_utf8[] = {0xc0u, 0xafu};
    assert(!reaper_harw_value_parse(invalid_utf8, sizeof invalid_utf8,
                                    &value, &error));
    const unsigned char raw_nul[] = {'n', 0u, 'l', 'l'};
    assert(!reaper_harw_value_parse(raw_nul, sizeof raw_nul, &value, &error));

    const size_t opens = REAPER_HARW_VALUE_MAX_DEPTH + 1u;
    const size_t deep_length = opens * 2u + 1u;
    char *deep = (char *)malloc(deep_length + 1u);
    assert(deep != NULL);
    memset(deep, '[', opens);
    deep[opens] = '0';
    memset(deep + opens + 1u, ']', opens);
    const size_t total = opens * 2u + 1u;
    deep[total] = '\0';
    assert(!parse_value(deep, &value, &error));
    free(deep);

    const size_t object_capacity =
        REAPER_HARW_VALUE_MAX_OBJECT_FIELDS * 12u + 3u;
    char *wide = (char *)malloc(object_capacity);
    assert(wide != NULL);
    size_t used = 0u;
    wide[used++] = '{';
    for (unsigned i = 0u; i <= REAPER_HARW_VALUE_MAX_OBJECT_FIELDS; ++i) {
        if (i != 0u) wide[used++] = ',';
        const int written = snprintf(wide + used, object_capacity - used,
                                     "k%u:0", i);
        assert(written > 0);
        used += (size_t)written;
    }
    wide[used++] = '}';
    wide[used] = '\0';
    assert(!parse_value(wide, &value, &error));
    free(wide);
}

static void strict_json_grammar_test(void)
{
    static const char valid[] =
        "{\"key\":\"value\",\"items\":[null,true,false,-12.5e+2],"
        "\"escaped\":\"\\uD83D\\uDE00\"}";
    ReaperHarwValue value;
    ReaperHarwValueError error;
    assert(reaper_harw_value_parse_json(valid, sizeof valid - 1u,
                                        &value, &error));
    reaper_harw_value_free(&value);

    static const char *const invalid[] = {
        "{bare: 1}",
        "# comments are HARW-only\nnull",
        "i32(7)",
        "$17",
        "{\"key\":\"\\u{1F600}\"}",
        "{\"key\": 1,}"
    };
    for (size_t i = 0u; i < sizeof invalid / sizeof invalid[0]; ++i) {
        assert(!reaper_harw_value_parse_json(
            invalid[i], strlen(invalid[i]), &value, &error));
        assert(value.nodes == NULL);
        assert(error.message[0] != '\0');
    }
}

static void dictionary_resolution_test(void)
{
    ReaperHarwDictionary dictionary;
    ReaperHarwValue value;
    ReaperHarwValueError error;
    reaper_harw_dictionary_init(&dictionary);
    assert(reaper_harw_dictionary_advance_epoch(&dictionary, 3u, &error));
    assert(reaper_harw_dictionary_add(
        &dictionary, 17u, "device", 6u, &error));
    assert(reaper_harw_dictionary_add(
        &dictionary, 18u, "sensor", 6u, &error));

    static const char source[] = "{$17:$18}";
    assert(parse_value(source, &value, &error));
    assert(reaper_harw_value_resolve_dictionary(
        &value, &dictionary, 3u, &error));
    const ReaperHarwValueNode *field =
        &value.nodes[value.nodes[value.root].first_child];
    assert(strcmp(field->key, "device") == 0);
    assert(field->key_is_dictionary_ref == 0);
    assert(field->kind == REAPER_HARW_VALUE_STRING);
    assert(strcmp(field->text, "sensor") == 0);

    FILE *harw = tmpfile();
    FILE *json = tmpfile();
    assert(harw != NULL && json != NULL);
    assert(reaper_harw_value_write_harw(&value, harw));
    assert(reaper_harw_value_write_json(&value, json));
    char *harw_text = read_stream(harw);
    char *json_text = read_stream(json);
    assert(strcmp(harw_text, "{device:\"sensor\"}\n") == 0);
    assert(strcmp(json_text, "{\"device\":\"sensor\"}\n") == 0);
    free(harw_text);
    free(json_text);
    fclose(harw);
    fclose(json);
    reaper_harw_value_free(&value);

    assert(parse_value(source, &value, &error));
    assert(!reaper_harw_value_resolve_dictionary(
        &value, &dictionary, 2u, &error));
    field = &value.nodes[value.nodes[value.root].first_child];
    assert(field->key_is_dictionary_ref != 0);
    assert(field->kind == REAPER_HARW_VALUE_DICTIONARY_REF);
    reaper_harw_value_free(&value);

    static const char unresolved[] = "{known:$19,other:$18}";
    assert(parse_value(unresolved, &value, &error));
    assert(!reaper_harw_value_resolve_dictionary(
        &value, &dictionary, 3u, &error));
    uint32_t child = value.nodes[value.root].first_child;
    assert(value.nodes[child].kind == REAPER_HARW_VALUE_DICTIONARY_REF);
    child = value.nodes[child].next_sibling;
    assert(value.nodes[child].kind == REAPER_HARW_VALUE_DICTIONARY_REF);
    reaper_harw_value_free(&value);

    assert(reaper_harw_dictionary_add(
        &dictionary, 19u, "name", 4u, &error));
    static const char collision[] = "{name:1,$19:2}";
    assert(parse_value(collision, &value, &error));
    assert(!reaper_harw_value_resolve_dictionary(
        &value, &dictionary, 3u, &error));
    child = value.nodes[value.root].first_child;
    assert(value.nodes[child].key_is_dictionary_ref == 0);
    child = value.nodes[child].next_sibling;
    assert(value.nodes[child].key_is_dictionary_ref != 0);
    reaper_harw_value_free(&value);

    assert(!reaper_harw_dictionary_add(
        &dictionary, 17u, "redefined", 9u, &error));
    assert(!reaper_harw_dictionary_advance_epoch(
        &dictionary, 2u, &error));
    reaper_harw_dictionary_free(&dictionary);
}

static void schema_validation_and_evolution_test(void)
{
    ReaperHarwSchema v1;
    ReaperHarwSchema v2;
    ReaperHarwSchema breaking;
    ReaperHarwValue value;
    ReaperHarwValueError error;

    assert(reaper_harw_schema_init(
        &v1, "cpu.sample", 10u, 1u, 1u, 0, &error));
    assert(reaper_harw_schema_add_field(
        &v1, "cpu", 3u, REAPER_HARW_VALUE_TYPED,
        "f64", 3u, 1, &error));
    assert(reaper_harw_schema_add_field(
        &v1, "state", 5u, REAPER_HARW_VALUE_STRING,
        NULL, 0u, 0, &error));
    assert(!reaper_harw_schema_add_field(
        &v1, "cpu", 3u, REAPER_HARW_VALUE_NUMBER,
        NULL, 0u, 0, &error));

    static const char valid[] = "{cpu:f64(0.75),state:\"ready\"}";
    assert(parse_value(valid, &value, &error));
    assert(reaper_harw_schema_validate(&value, &v1, &error));
    reaper_harw_value_free(&value);

    static const char missing[] = "{state:\"ready\"}";
    assert(parse_value(missing, &value, &error));
    assert(!reaper_harw_schema_validate(&value, &v1, &error));
    reaper_harw_value_free(&value);

    static const char wrong_type[] = "{cpu:0.75}";
    assert(parse_value(wrong_type, &value, &error));
    assert(!reaper_harw_schema_validate(&value, &v1, &error));
    reaper_harw_value_free(&value);

    static const char unknown[] = "{cpu:f64(0.75),state:\"ready\",extra:true}";
    assert(parse_value(unknown, &value, &error));
    assert(!reaper_harw_schema_validate(&value, &v1, &error));
    reaper_harw_value_free(&value);

    assert(reaper_harw_schema_init(
        &v2, "cpu.sample", 10u, 2u, 2u, 0, &error));
    assert(reaper_harw_schema_add_field(
        &v2, "cpu", 3u, REAPER_HARW_VALUE_TYPED,
        "f64", 3u, 1, &error));
    assert(reaper_harw_schema_add_field(
        &v2, "state", 5u, REAPER_HARW_VALUE_STRING,
        NULL, 0u, 0, &error));
    assert(reaper_harw_schema_add_field(
        &v2, "firmware", 8u, REAPER_HARW_VALUE_STRING,
        NULL, 0u, 0, &error));
    assert(reaper_harw_schema_can_evolve(&v1, &v2, &error));

    assert(reaper_harw_schema_init(
        &breaking, "cpu.sample", 10u, 3u, 3u, 0, &error));
    assert(reaper_harw_schema_add_field(
        &breaking, "cpu", 3u, REAPER_HARW_VALUE_TYPED,
        "f64", 3u, 1, &error));
    assert(reaper_harw_schema_add_field(
        &breaking, "state", 5u, REAPER_HARW_VALUE_STRING,
        NULL, 0u, 0, &error));
    assert(reaper_harw_schema_add_field(
        &breaking, "serial", 6u, REAPER_HARW_VALUE_STRING,
        NULL, 0u, 1, &error));
    assert(!reaper_harw_schema_can_evolve(&v2, &breaking, &error));

    reaper_harw_schema_free(&breaking);
    reaper_harw_schema_free(&v2);
    reaper_harw_schema_free(&v1);
}

int main(void)
{
    json_base_value_test();
    typed_value_test();
    canonical_key_order_test();
    unicode_test();
    invalid_syntax_test();
    json_export_refusal_test();
    comments_and_bare_keys_test();
    resource_and_utf8_limits_test();
    strict_json_grammar_test();
    dictionary_resolution_test();
    schema_validation_and_evolution_test();
    puts("native HARW value tests: 11 groups passed");
    return 0;
}
