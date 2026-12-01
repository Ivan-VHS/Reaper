#include "reaper/music_genre.h"
#include "reaper/lexer.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    FIELD_BPM_MIN = 0,
    FIELD_BPM_MAX,
    FIELD_METER_NUMERATOR,
    FIELD_METER_DENOMINATOR,
    FIELD_SWING_MIN,
    FIELD_SWING_MAX,
    FIELD_DENSITY_MIN,
    FIELD_DENSITY_MAX,
    FIELD_ENERGY_MIN,
    FIELD_ENERGY_MAX,
    FIELD_AGGRESSION,
    FIELD_BRIGHTNESS,
    FIELD_SAMPLE_AFFINITY,
    FIELD_REQUIRED_ROLES,
    FIELD_OPTIONAL_ROLES,
    FIELD_SEED,
    FIELD_COUNT
};

typedef struct {
    const ReaperTokenArray *tokens;
    size_t position;
    ReaperMusicGenreErrorV1 *error;
} GenreParser;

static void set_error(ReaperMusicGenreErrorV1 *error, size_t line,
                      size_t column, const char *message)
{
    if (error == NULL) return;
    error->line = line;
    error->column = column;
    (void)snprintf(error->message, sizeof error->message, "%s", message);
}

static const ReaperToken *peek(const GenreParser *parser)
{
    if (parser == NULL || parser->tokens == NULL ||
        parser->position >= parser->tokens->length) return NULL;
    return &parser->tokens->items[parser->position];
}

static int token_is(const GenreParser *parser, const char *text)
{
    const ReaperToken *token = peek(parser);
    return token != NULL && strcmp(token->text, text) == 0;
}

static void skip_separators(GenreParser *parser)
{
    while (peek(parser) != NULL &&
           (peek(parser)->kind == REAPER_TOK_NEWLINE || token_is(parser, ";"))) {
        ++parser->position;
    }
}

static int fail_at(GenreParser *parser, const char *message)
{
    const ReaperToken *token = peek(parser);
    set_error(parser != NULL ? parser->error : NULL,
              token != NULL ? token->line : 1u,
              token != NULL ? token->column : 1u,
              message);
    return 0;
}

static int expect(GenreParser *parser, const char *text, const char *message)
{
    if (!token_is(parser, text)) return fail_at(parser, message);
    ++parser->position;
    return 1;
}

static int parse_number(GenreParser *parser, double *value)
{
    const ReaperToken *token = peek(parser);
    char *end = NULL;
    double parsed;

    if (token == NULL || token->kind != REAPER_TOK_NUMBER)
        return fail_at(parser, "expected a numeric field value");

    errno = 0;
    parsed = strtod(token->text, &end);
    if (errno != 0 || end == token->text || *end != '\0' || !isfinite(parsed))
        return fail_at(parser, "numeric field value is invalid or out of range");

    *value = parsed;
    ++parser->position;
    return 1;
}

static int parse_unsigned(GenreParser *parser, uint64_t maximum, uint64_t *value)
{
    const ReaperToken *token = peek(parser);
    char *end = NULL;
    unsigned long long parsed;

    if (token == NULL || token->kind != REAPER_TOK_NUMBER)
        return fail_at(parser, "expected a non-negative integer field value");

    if (token->text[0] == '-' || token->text[0] == '+')
        return fail_at(parser, "integer field values must be unsigned");
    errno = 0;
    parsed = strtoull(token->text, &end, 10);
    if (errno != 0 || end == token->text || *end != '\0' ||
        (uint64_t)parsed > maximum)
        return fail_at(parser, "integer field value is invalid or out of range");

    *value = (uint64_t)parsed;
    ++parser->position;
    return 1;
}

static int set_field(GenreParser *parser, ReaperMusicGenreProfileV1 *profile,
                     const char *field, uint32_t *seen)
{
    double number = 0.0;
    uint64_t integer = 0u;
    int field_index = -1;
    const uint32_t u32_max = UINT32_MAX;

    if (strcmp(field, "bpm_min") == 0) field_index = FIELD_BPM_MIN;
    else if (strcmp(field, "bpm_max") == 0) field_index = FIELD_BPM_MAX;
    else if (strcmp(field, "meter_numerator") == 0) field_index = FIELD_METER_NUMERATOR;
    else if (strcmp(field, "meter_denominator") == 0) field_index = FIELD_METER_DENOMINATOR;
    else if (strcmp(field, "swing_min") == 0) field_index = FIELD_SWING_MIN;
    else if (strcmp(field, "swing_max") == 0) field_index = FIELD_SWING_MAX;
    else if (strcmp(field, "density_min") == 0) field_index = FIELD_DENSITY_MIN;
    else if (strcmp(field, "density_max") == 0) field_index = FIELD_DENSITY_MAX;
    else if (strcmp(field, "energy_min") == 0) field_index = FIELD_ENERGY_MIN;
    else if (strcmp(field, "energy_max") == 0) field_index = FIELD_ENERGY_MAX;
    else if (strcmp(field, "aggression") == 0) field_index = FIELD_AGGRESSION;
    else if (strcmp(field, "brightness") == 0) field_index = FIELD_BRIGHTNESS;
    else if (strcmp(field, "sample_affinity") == 0) field_index = FIELD_SAMPLE_AFFINITY;
    else if (strcmp(field, "required_roles") == 0) field_index = FIELD_REQUIRED_ROLES;
    else if (strcmp(field, "optional_roles") == 0) field_index = FIELD_OPTIONAL_ROLES;
    else if (strcmp(field, "seed") == 0) field_index = FIELD_SEED;

    if (field_index < 0) return fail_at(parser, "unknown genre profile field");
    if ((*seen & (1u << (unsigned)field_index)) != 0u)
        return fail_at(parser, "genre profile field is declared more than once");
    if (!expect(parser, ":", "expected ':' after genre profile field")) return 0;

    if (field_index <= FIELD_METER_DENOMINATOR ||
        field_index == FIELD_REQUIRED_ROLES || field_index == FIELD_OPTIONAL_ROLES ||
        field_index == FIELD_SEED) {
        uint64_t maximum = field_index == FIELD_SEED ? UINT64_MAX : (uint64_t)u32_max;
        if (!parse_unsigned(parser, maximum, &integer)) return 0;
        switch (field_index) {
        case FIELD_BPM_MIN: profile->bpm_min = (uint32_t)integer; break;
        case FIELD_BPM_MAX: profile->bpm_max = (uint32_t)integer; break;
        case FIELD_METER_NUMERATOR: profile->meter_numerator = (uint32_t)integer; break;
        case FIELD_METER_DENOMINATOR: profile->meter_denominator = (uint32_t)integer; break;
        case FIELD_REQUIRED_ROLES: profile->required_roles = (uint32_t)integer; break;
        case FIELD_OPTIONAL_ROLES: profile->optional_roles = (uint32_t)integer; break;
        case FIELD_SEED: profile->seed = integer; break;
        default: return fail_at(parser, "internal genre field mapping error");
        }
    } else {
        if (!parse_number(parser, &number)) return 0;
        switch (field_index) {
        case FIELD_SWING_MIN: profile->swing_min = number; break;
        case FIELD_SWING_MAX: profile->swing_max = number; break;
        case FIELD_DENSITY_MIN: profile->density_min = number; break;
        case FIELD_DENSITY_MAX: profile->density_max = number; break;
        case FIELD_ENERGY_MIN: profile->energy_min = number; break;
        case FIELD_ENERGY_MAX: profile->energy_max = number; break;
        case FIELD_AGGRESSION: profile->aggression = number; break;
        case FIELD_BRIGHTNESS: profile->brightness = number; break;
        case FIELD_SAMPLE_AFFINITY: profile->sample_affinity = number; break;
        default: return fail_at(parser, "internal genre field mapping error");
        }
    }

    *seen |= 1u << (unsigned)field_index;
    return 1;
}

static int valid_profile_id(const char *id)
{
    if (id == NULL || !((id[0] >= 'A' && id[0] <= 'Z') ||
                        (id[0] >= 'a' && id[0] <= 'z') || id[0] == '_')) return 0;
    for (size_t index = 1u; id[index] != '\0'; ++index) {
        const char value = id[index];
        if (!((value >= 'A' && value <= 'Z') ||
              (value >= 'a' && value <= 'z') ||
              (value >= '0' && value <= '9') ||
              value == '_' || value == '-')) return 0;
    }
    return 1;
}

int reaper_music_genre_validate_v1(
    const ReaperMusicGenreProfileV1 *profile,
    ReaperMusicGenreErrorV1 *error)
{
    if (error != NULL) memset(error, 0, sizeof *error);
    if (profile == NULL) {
        set_error(error, 1u, 1u, "genre profile is required");
        return 0;
    }
    if (memchr(profile->id, '\0', sizeof profile->id) == NULL ||
        !valid_profile_id(profile->id)) {
        set_error(error, 1u, 1u, "genre id must be a terminated ASCII identifier");
        return 0;
    }
    if (profile->bpm_min < 20u || profile->bpm_max > 400u ||
        profile->bpm_min > profile->bpm_max) {
        set_error(error, 1u, 1u, "BPM range must be ordered inside 20..400");
        return 0;
    }
    if (profile->meter_numerator == 0u || profile->meter_numerator > 64u ||
        profile->meter_denominator == 0u || profile->meter_denominator > 64u ||
        (profile->meter_denominator & (profile->meter_denominator - 1u)) != 0u) {
        set_error(error, 1u, 1u, "meter numerator must be 1..64 and denominator a power of two in 1..64");
        return 0;
    }
#define RANGE_OK(minimum, maximum) \
    (isfinite(minimum) && isfinite(maximum) && (minimum) >= 0.0 && \
     (maximum) <= 1.0 && (minimum) <= (maximum))
    if (!RANGE_OK(profile->swing_min, profile->swing_max) ||
        !RANGE_OK(profile->density_min, profile->density_max) ||
        !RANGE_OK(profile->energy_min, profile->energy_max)) {
        set_error(error, 1u, 1u, "swing, density and energy ranges must be ordered inside 0..1");
        return 0;
    }
    if (!isfinite(profile->aggression) || profile->aggression < 0.0 ||
        profile->aggression > 1.0 || !isfinite(profile->brightness) ||
        profile->brightness < 0.0 || profile->brightness > 1.0 ||
        !isfinite(profile->sample_affinity) || profile->sample_affinity < 0.0 ||
        profile->sample_affinity > 1.0) {
        set_error(error, 1u, 1u, "genre texture dimensions must be finite values inside 0..1");
        return 0;
    }
#undef RANGE_OK
    const uint32_t allowed_roles = REAPER_MUSIC_ROLE_KICK | REAPER_MUSIC_ROLE_SNARE |
        REAPER_MUSIC_ROLE_HAT | REAPER_MUSIC_ROLE_BASS | REAPER_MUSIC_ROLE_SAMPLE |
        REAPER_MUSIC_ROLE_PAD | REAPER_MUSIC_ROLE_LEAD | REAPER_MUSIC_ROLE_FX;
    if (((profile->required_roles | profile->optional_roles) & ~allowed_roles) != 0u) {
        set_error(error, 1u, 1u, "genre role masks contain unknown role bits");
        return 0;
    }
    if ((profile->required_roles & profile->optional_roles) != 0u) {
        set_error(error, 1u, 1u, "a role cannot be both required and optional");
        return 0;
    }
    return 1;
}

int reaper_music_genre_parse_v1(
    const char *source,
    ReaperMusicGenreProfileV1 *profile,
    ReaperMusicGenreErrorV1 *error)
{
    ReaperTokenArray tokens = {0};
    ReaperLexError lex_error = {{0}, 0u, 0u};
    ReaperMusicGenreProfileV1 parsed = {0};
    GenreParser parser;
    uint32_t seen = 0u;
    const ReaperToken *name;
    int ok = 0;

    if (error != NULL) memset(error, 0, sizeof *error);
    if (source == NULL || profile == NULL) {
        set_error(error, 1u, 1u, "source and output profile are required");
        return 0;
    }
    if (!reaper_lex(source, &tokens, &lex_error)) {
        set_error(error, lex_error.line, lex_error.column, lex_error.message);
        return 0;
    }
    parser = (GenreParser){&tokens, 0u, error};
    skip_separators(&parser);
    if (!token_is(&parser, "genre")) {
        fail_at(&parser, "expected 'genre' declaration");
        goto cleanup;
    }
    ++parser.position;
    name = peek(&parser);
    if (name == NULL || (name->kind != REAPER_TOK_IDENTIFIER &&
                         name->kind != REAPER_TOK_STRING)) {
        fail_at(&parser, "expected genre identifier after 'genre'");
        goto cleanup;
    }
    if (strlen(name->text) == 0u || strlen(name->text) >= sizeof parsed.id) {
        fail_at(&parser, "genre identifier exceeds the 63-byte limit");
        goto cleanup;
    }
    (void)snprintf(parsed.id, sizeof parsed.id, "%s", name->text);
    ++parser.position;
    skip_separators(&parser);
    if (!expect(&parser, "{", "expected '{' after genre identifier")) goto cleanup;

    for (;;) {
        const ReaperToken *field;
        skip_separators(&parser);
        if (token_is(&parser, "}")) {
            ++parser.position;
            break;
        }
        field = peek(&parser);
        if (field == NULL || field->kind == REAPER_TOK_EOF) {
            fail_at(&parser, "genre declaration is missing closing '}'");
            goto cleanup;
        }
        if (field->kind != REAPER_TOK_IDENTIFIER) {
            fail_at(&parser, "expected a genre profile field name");
            goto cleanup;
        }
        ++parser.position;
        if (!set_field(&parser, &parsed, field->text, &seen)) goto cleanup;
    }

    skip_separators(&parser);
    if (peek(&parser) == NULL || peek(&parser)->kind != REAPER_TOK_EOF) {
        fail_at(&parser, "unexpected content after genre declaration");
        goto cleanup;
    }
    if (seen != ((1u << FIELD_COUNT) - 1u)) {
        fail_at(&parser, "genre declaration must define all 16 required fields");
        goto cleanup;
    }
    if (!reaper_music_genre_validate_v1(&parsed, error)) goto cleanup;
    *profile = parsed;
    ok = 1;

cleanup:
    reaper_tokens_free(&tokens);
    return ok;
}

int reaper_music_genre_accepts_v1(
    const ReaperMusicGenreProfileV1 *profile,
    uint32_t bpm,
    double swing,
    double density,
    double energy,
    uint32_t present_roles)
{
    ReaperMusicGenreErrorV1 error;
    if (!reaper_music_genre_validate_v1(profile, &error)) return 0;
    if (bpm < profile->bpm_min || bpm > profile->bpm_max) return 0;
    if (!isfinite(swing) || swing < profile->swing_min || swing > profile->swing_max) return 0;
    if (!isfinite(density) || density < profile->density_min || density > profile->density_max) return 0;
    if (!isfinite(energy) || energy < profile->energy_min || energy > profile->energy_max) return 0;
    return (present_roles & profile->required_roles) == profile->required_roles;
}

static double midpoint(double minimum, double maximum)
{
    return (minimum + maximum) * 0.5;
}

double reaper_music_genre_distance_v1(
    const ReaperMusicGenreProfileV1 *left,
    const ReaperMusicGenreProfileV1 *right)
{
    ReaperMusicGenreErrorV1 error;
    double delta[7];
    double sum = 0.0;
    if (!reaper_music_genre_validate_v1(left, &error) ||
        !reaper_music_genre_validate_v1(right, &error)) return NAN;

    delta[0] = ((double)left->bpm_min + (double)left->bpm_max -
                (double)right->bpm_min - (double)right->bpm_max) / (2.0 * 380.0);
    delta[1] = midpoint(left->swing_min, left->swing_max) -
               midpoint(right->swing_min, right->swing_max);
    delta[2] = midpoint(left->density_min, left->density_max) -
               midpoint(right->density_min, right->density_max);
    delta[3] = midpoint(left->energy_min, left->energy_max) -
               midpoint(right->energy_min, right->energy_max);
    delta[4] = left->aggression - right->aggression;
    delta[5] = left->brightness - right->brightness;
    delta[6] = left->sample_affinity - right->sample_affinity;
    for (size_t index = 0u; index < sizeof delta / sizeof delta[0]; ++index)
        sum += delta[index] * delta[index];
    return sqrt(sum / (double)(sizeof delta / sizeof delta[0]));
}

int reaper_music_genre_blend_v1(
    const ReaperMusicGenreProfileV1 *left,
    const ReaperMusicGenreProfileV1 *right,
    double left_weight,
    double right_weight,
    const char *output_id,
    ReaperMusicGenreProfileV1 *output,
    ReaperMusicGenreErrorV1 *error)
{
    ReaperMusicGenreProfileV1 result;
    ReaperMusicGenreErrorV1 validation;
    double total;
    if (error != NULL) memset(error, 0, sizeof *error);
    if (output == NULL || output_id == NULL || output_id[0] == '\0' ||
        strlen(output_id) >= REAPER_MUSIC_GENRE_ID_CAPACITY) {
        set_error(error, 1u, 1u, "a non-empty output id shorter than 64 bytes is required");
        return 0;
    }
    if (!reaper_music_genre_validate_v1(left, &validation) ||
        !reaper_music_genre_validate_v1(right, &validation)) {
        set_error(error, 1u, 1u, "both source genre profiles must be valid");
        return 0;
    }
    if (left->meter_numerator != right->meter_numerator ||
        left->meter_denominator != right->meter_denominator) {
        set_error(error, 1u, 1u, "genre blend v1 requires identical time signatures");
        return 0;
    }
    if (!isfinite(left_weight) || !isfinite(right_weight) ||
        left_weight < 0.0 || right_weight < 0.0 ||
        left_weight + right_weight <= 0.0) {
        set_error(error, 1u, 1u, "blend weights must be finite, non-negative and not both zero");
        return 0;
    }
    total = left_weight + right_weight;
#define BLEND(member) ((left->member * left_weight + right->member * right_weight) / total)
    memset(&result, 0, sizeof result);
    (void)snprintf(result.id, sizeof result.id, "%s", output_id);
    result.bpm_min = (uint32_t)floor(BLEND(bpm_min));
    result.bpm_max = (uint32_t)ceil(BLEND(bpm_max));
    result.meter_numerator = left->meter_numerator;
    result.meter_denominator = left->meter_denominator;
    result.swing_min = BLEND(swing_min);
    result.swing_max = BLEND(swing_max);
    result.density_min = BLEND(density_min);
    result.density_max = BLEND(density_max);
    result.energy_min = BLEND(energy_min);
    result.energy_max = BLEND(energy_max);
    result.aggression = BLEND(aggression);
    result.brightness = BLEND(brightness);
    result.sample_affinity = BLEND(sample_affinity);
    result.required_roles = left->required_roles | right->required_roles;
    result.optional_roles = (left->optional_roles | right->optional_roles) & ~result.required_roles;
    result.seed = left->seed ^ (right->seed + UINT64_C(0x9E3779B97F4A7C15));
#undef BLEND
    if (!reaper_music_genre_validate_v1(&result, error)) return 0;
    *output = result;
    return 1;
}
