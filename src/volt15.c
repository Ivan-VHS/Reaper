#include "reaper/volt15.h"

#include <inttypes.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

typedef ReaperVolt15Status (*Volt15Runner)(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
);

typedef struct {
    ReaperVolt15Module info;
    Volt15Runner run;
} Volt15Entry;

static void clear_error(ReaperVolt15Error *error) {
    if (error == NULL) return;
    error->code = REAPER_VOLT15_OK;
    error->module_id = 0U;
    error->message[0] = '\0';
}

static ReaperVolt15Status fail(
    ReaperVolt15Error *error,
    ReaperVolt15Status code,
    uint32_t module_id,
    const char *message
) {
    if (error != NULL) {
        error->code = code;
        error->module_id = module_id;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return code;
}

static int ascii_space(unsigned char value) {
    return value == (unsigned char)' ' || value == (unsigned char)'\t' ||
           value == (unsigned char)'\n' || value == (unsigned char)'\r' ||
           value == (unsigned char)'\f' || value == (unsigned char)'\v';
}

static unsigned char ascii_lower(unsigned char value) {
    if (value >= (unsigned char)'A' && value <= (unsigned char)'Z') {
        return (unsigned char)(value + ((unsigned char)'a' - (unsigned char)'A'));
    }
    return value;
}

static int contains_ascii_casefold(const char *haystack, const char *needle) {
    size_t needle_length;
    if (haystack == NULL || needle == NULL) return 0;
    needle_length = strlen(needle);
    if (needle_length == 0U) return 1;
    for (const char *start = haystack; *start != '\0'; ++start) {
        size_t index = 0U;
        while (index < needle_length && start[index] != '\0' &&
               ascii_lower((unsigned char)start[index]) ==
                   ascii_lower((unsigned char)needle[index])) {
            ++index;
        }
        if (index == needle_length) return 1;
    }
    return 0;
}

/* Strict, locale-independent decimal parser for bounded CLI/API parameters. */
static int parse_decimal(const char *text, double *out) {
    const char *cursor = text;
    int negative = 0;
    int digits = 0;
    int exponent = 0;
    int exponent_negative = 0;
    long double value = 0.0L;
    long double fraction_scale = 0.1L;

    if (text == NULL || out == NULL) return 0;
    while (ascii_space((unsigned char)*cursor)) ++cursor;
    if (*cursor == '+' || *cursor == '-') {
        negative = (*cursor == '-');
        ++cursor;
    }

    while (*cursor >= '0' && *cursor <= '9') {
        digits = 1;
        value = value * 10.0L + (long double)(*cursor - '0');
        if (value > 1000000.0L) return 0;
        ++cursor;
    }

    if (*cursor == '.') {
        ++cursor;
        while (*cursor >= '0' && *cursor <= '9') {
            digits = 1;
            value += (long double)(*cursor - '0') * fraction_scale;
            fraction_scale *= 0.1L;
            ++cursor;
        }
    }
    if (digits == 0) return 0;

    if (*cursor == 'e' || *cursor == 'E') {
        int exponent_digits = 0;
        ++cursor;
        if (*cursor == '+' || *cursor == '-') {
            exponent_negative = (*cursor == '-');
            ++cursor;
        }
        while (*cursor >= '0' && *cursor <= '9') {
            exponent_digits = 1;
            if (exponent > 18) return 0;
            exponent = exponent * 10 + (*cursor - '0');
            ++cursor;
        }
        if (exponent_digits == 0 || exponent > 18) return 0;
    }

    while (ascii_space((unsigned char)*cursor)) ++cursor;
    if (*cursor != '\0') return 0;

    if (exponent != 0) {
        long double scale = 1.0L;
        for (int index = 0; index < exponent; ++index) scale *= 10.0L;
        if (exponent_negative) value /= scale;
        else value *= scale;
    }
    if (negative) value = -value;
    if (!isfinite((double)value) || value > 1000000.0L || value < -1000000.0L) {
        return 0;
    }
    *out = (double)value;
    return 1;
}

static int parse_integer(const char *text, int *out) {
    double value = 0.0;
    if (out == NULL || !parse_decimal(text, &value) || trunc(value) != value ||
        value < -1000000.0 || value > 1000000.0) {
        return 0;
    }
    *out = (int)value;
    return 1;
}

/* Format bounded decimal output without locale-dependent decimal separators. */
static int fixed_ascii(double value, unsigned decimals, char *output, size_t capacity) {
    uint64_t scale;
    uint64_t scaled;
    uint64_t whole;
    uint64_t fraction;
    double absolute;
    int written;
    const char *sign;

    if (output == NULL || capacity == 0U || !isfinite(value) ||
        (decimals != 1U && decimals != 2U) || fabs(value) > 1000000.0) {
        return 0;
    }
    scale = decimals == 1U ? UINT64_C(10) : UINT64_C(100);
    absolute = fabs(value);
    scaled = (uint64_t)floor(absolute * (double)scale + 0.5);
    whole = scaled / scale;
    fraction = scaled % scale;
    sign = signbit(value) != 0 ? "-" : "";
    if (decimals == 1U) {
        written = snprintf(output, capacity, "%s%" PRIu64 ".%" PRIu64,
                           sign, whole, fraction);
    } else {
        written = snprintf(output, capacity, "%s%" PRIu64 ".%02" PRIu64,
                           sign, whole, fraction);
    }
    return written >= 0 && (size_t)written < capacity;
}

static int result_summary(
    ReaperVolt15Result *result,
    const char *format,
    ...
) {
    int written;
    va_list arguments;
    va_start(arguments, format);
    written = vsnprintf(result->summary, sizeof result->summary, format, arguments);
    va_end(arguments);
    return written >= 0 && (size_t)written < sizeof result->summary;
}

static void begin_result(
    ReaperVolt15Result *result,
    const ReaperVolt15Module *module
) {
    (void)memset(result, 0, sizeof *result);
    result->abi_version = REAPER_VOLT15_ABI_VERSION;
    result->struct_size = (uint32_t)sizeof *result;
    result->module_id = module->id;
    result->score = 0.0;
    result->ok = 1U;
    (void)snprintf(result->title, sizeof result->title, "%s", module->title);
    (void)snprintf(result->archetype, sizeof result->archetype, "%s", module->archetype);
}

static const char *parameter(const ReaperVolt15Context *context) {
    return context->param != NULL ? context->param : "";
}

static int numeric_parameter(
    const ReaperVolt15Context *context,
    double fallback,
    double *value,
    ReaperVolt15Error *error,
    uint32_t module_id
) {
    const char *text = parameter(context);
    if (text[0] == '\0') {
        *value = fallback;
        return 1;
    }
    if (!parse_decimal(text, value)) {
        (void)fail(error, REAPER_VOLT15_INVALID_PARAMETER, module_id,
                   "parameter must be a finite ASCII decimal in the supported range");
        return 0;
    }
    return 1;
}

static int integer_parameter(
    const ReaperVolt15Context *context,
    int fallback,
    int *value,
    ReaperVolt15Error *error,
    uint32_t module_id
) {
    const char *text = parameter(context);
    if (text[0] == '\0') {
        *value = fallback;
        return 1;
    }
    if (!parse_integer(text, value)) {
        (void)fail(error, REAPER_VOLT15_INVALID_PARAMETER, module_id,
                   "parameter must be a whole decimal number in the supported range");
        return 0;
    }
    return 1;
}

static ReaperVolt15Status finish_result(
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    if (!isfinite(result->score) || result->score < -1000000.0 ||
        result->score > 1000000.0) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, result->module_id,
                    "handler produced a non-finite or out-of-range score");
    }
    if (memchr(result->title, '\0', sizeof result->title) == NULL ||
        memchr(result->archetype, '\0', sizeof result->archetype) == NULL ||
        memchr(result->summary, '\0', sizeof result->summary) == NULL) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, result->module_id,
                    "handler produced an unterminated result field");
    }
    return REAPER_VOLT15_OK;
}

/* 01 — Split-Screen Hero & Kinetic Type Engine. */
static ReaperVolt15Status run_split_hero(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    double ratio = 0.58;
    char delta[32], contrast[32];
    int left;
    int right;
    if (!numeric_parameter(context, 0.58, &ratio, error, 1U)) return error != NULL ? error->code : REAPER_VOLT15_INVALID_PARAMETER;
    if (ratio <= 0.1 || ratio >= 0.95) ratio = 0.58;
    left = (int)floor(ratio * 100.0 + 0.5);
    right = 100 - left;
    if (!fixed_ascii((ratio - 0.5) * 12.0, 2U, delta, sizeof delta) ||
        !fixed_ascii(18.4, 1U, contrast, sizeof contrast)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 1U, "cannot format split-screen metrics");
    }
    result->score = 18.4;
    if (!result_summary(result,
        "Split %d%% [BLACK %s + YELLOW %s] / %d%% [WHITE %s]; kinetic kerning delta=%s; contrast_idx=%s",
        left, REAPER_VOLT15_PALETTE_BLACK, REAPER_VOLT15_PALETTE_YELLOW,
        right, REAPER_VOLT15_PALETTE_WHITE, delta, contrast)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 1U, "split-screen summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

/* 02 — Bento Grid Telemetry Matrix. */
static ReaperVolt15Status run_bento_grid(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    int columns = 4;
    int cells;
    uint32_t load;
    if (!integer_parameter(context, 4, &columns, error, 2U)) return error != NULL ? error->code : REAPER_VOLT15_INVALID_PARAMETER;
    if (columns < 2 || columns > 6) columns = 4;
    cells = columns * 3;
    load = 64U + ((context->seed + (uint32_t)columns * 17U) % 31U);
    result->score = (double)load;
    if (!result_summary(result,
        "Grid %dx3 (%d cells), yellow highlight slots=%d, telemetry_load=%u.0%%, gutter=12px",
        columns, cells, (cells + 2) / 3, (unsigned)load)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 2U, "bento summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

/* 03 — Brutalist Ticket & Manifest Rail. FNV-1a is a checksum, not a security hash. */
static ReaperVolt15Status run_manifest_rail(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    const char *tag = parameter(context)[0] != '\0' ? parameter(context) : "TREND-2026";
    uint32_t hash = UINT32_C(2166136261);
    char score[32];
    for (const unsigned char *cursor = (const unsigned char *)tag; *cursor != 0U; ++cursor) {
        hash ^= (uint32_t)*cursor;
        hash *= UINT32_C(16777619);
    }
    result->score = (double)(hash % 1000U) / 10.0;
    if (!fixed_ascii(result->score, 1U, score, sizeof score)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 3U, "cannot format manifest index");
    }
    if (!result_summary(result,
        "Manifest [%s] checksum=0x%08" PRIX32 ", border=2px solid %s, index_score=%s",
        tag, hash, REAPER_VOLT15_PALETTE_BLACK, score)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 3U, "manifest summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

/* 04 — Swiss Grid Editorial Spread. */
static ReaperVolt15Status run_swiss_editorial(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    double leading = 1.45;
    double readability;
    char leading_text[32], score[32];
    if (!numeric_parameter(context, 1.45, &leading, error, 4U)) return error != NULL ? error->code : REAPER_VOLT15_INVALID_PARAMETER;
    if (leading < 1.1 || leading > 2.2) leading = 1.45;
    readability = 100.0 - fabs(leading - 1.5) * 35.0;
    result->score = readability;
    if (!fixed_ascii(leading, 2U, leading_text, sizeof leading_text) ||
        !fixed_ascii(readability, 1U, score, sizeof score)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 4U, "cannot format editorial metrics");
    }
    if (!result_summary(result,
        "12-col Swiss grid, line-height=%s, yellow rule accent=%s, readability_idx=%s",
        leading_text, REAPER_VOLT15_PALETTE_YELLOW, score)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 4U, "editorial summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

/* 05 — Command Palette & Keyboard HUD. */
static ReaperVolt15Status run_command_hud(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    const char *query = parameter(context)[0] != '\0' ? parameter(context) : "layout";
    size_t query_length = strlen(query);
    uint32_t matches = 1U + (uint32_t)((query_length * 3U + (context->seed % 5U)) % 9U);
    result->score = (double)matches * 11.0;
    if (!result_summary(result,
        "HUD filter='%s' -> %u commands matched, shortcut=Ctrl+K, active_badge=%s",
        query, (unsigned)matches, REAPER_VOLT15_PALETTE_YELLOW)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 5U, "command HUD summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

/* 06 — Interactive Slider / Parameter Sandbox. */
static ReaperVolt15Status run_parameter_sandbox(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    double position = 0.72;
    double eased;
    char position_text[32], eased_text[32];
    if (!numeric_parameter(context, 0.72, &position, error, 6U)) return error != NULL ? error->code : REAPER_VOLT15_INVALID_PARAMETER;
    if (position < 0.0) position = 0.0;
    if (position > 1.0) position = 1.0;
    eased = sin(position * 3.14159265358979323846 / 2.0) * 100.0;
    result->score = eased;
    if (!fixed_ascii(position, 2U, position_text, sizeof position_text) ||
        !fixed_ascii(eased, 2U, eased_text, sizeof eased_text)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 6U, "cannot format parameter sandbox metrics");
    }
    if (!result_summary(result,
        "Slider t=%s -> eased_output=%s%% (sine-out curve), surface=%s",
        position_text, eased_text, REAPER_VOLT15_PALETTE_WHITE)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 6U, "parameter sandbox summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

/* 07 — Timeline & Release Cadence Track. */
static ReaperVolt15Status run_timeline_track(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    int phases = 5;
    double cadence;
    char cadence_text[32];
    if (!integer_parameter(context, 5, &phases, error, 7U)) return error != NULL ? error->code : REAPER_VOLT15_INVALID_PARAMETER;
    if (phases < 2 || phases > 12) phases = 5;
    cadence = 72.5 + (double)phases * 3.2;
    result->score = cadence;
    if (!fixed_ascii(cadence, 1U, cadence_text, sizeof cadence_text)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 7U, "cannot format timeline cadence");
    }
    if (!result_summary(result,
        "%d milestone nodes along black rail, active_node=%s, cadence_idx=%s",
        phases, REAPER_VOLT15_PALETTE_YELLOW, cadence_text)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 7U, "timeline summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

/* 08 — Comparison Matrix & Decision Engine. */
static ReaperVolt15Status run_comparison_matrix(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    double contrast_weight = 0.45;
    double speed_weight;
    double total;
    char contrast_text[32], speed_text[32], score[32];
    if (!numeric_parameter(context, 0.45, &contrast_weight, error, 8U)) return error != NULL ? error->code : REAPER_VOLT15_INVALID_PARAMETER;
    if (contrast_weight < 0.0 || contrast_weight > 1.0) contrast_weight = 0.45;
    speed_weight = 1.0 - contrast_weight;
    total = contrast_weight * 94.0 + speed_weight * 88.0;
    result->score = total;
    if (!fixed_ascii(contrast_weight, 2U, contrast_text, sizeof contrast_text) ||
        !fixed_ascii(speed_weight, 2U, speed_text, sizeof speed_text) ||
        !fixed_ascii(total, 2U, score, sizeof score)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 8U, "cannot format comparison metrics");
    }
    if (!result_summary(result,
        "Weights contrast=%s / speed=%s -> top_variant_score=%s/100",
        contrast_text, speed_text, score)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 8U, "comparison summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

/* 09 — Docked Inspector & Properties Drawer. */
static ReaperVolt15Status run_inspector_drawer(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    int tokens = 24;
    result->score = 99.4;
    if (!integer_parameter(context, 24, &tokens, error, 9U)) return error != NULL ? error->code : REAPER_VOLT15_INVALID_PARAMETER;
    if (tokens < 4 || tokens > 128) tokens = 24;
    if (!result_summary(result,
        "Drawer synced %d design tokens (bg=%s, accent=%s, fg=%s), latency=0.4ms",
        tokens, REAPER_VOLT15_PALETTE_BLACK, REAPER_VOLT15_PALETTE_YELLOW,
        REAPER_VOLT15_PALETTE_WHITE)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 9U, "inspector summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

/* 10 — Floating Cards & Spatial Canvas. */
static ReaperVolt15Status run_spatial_canvas(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    int layers = 3;
    double depth;
    char score[32];
    if (!integer_parameter(context, 3, &layers, error, 10U)) return error != NULL ? error->code : REAPER_VOLT15_INVALID_PARAMETER;
    if (layers < 1 || layers > 8) layers = 3;
    depth = 70.0 + (double)layers * 6.5;
    result->score = depth;
    if (!fixed_ascii(depth, 1U, score, sizeof score)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 10U, "cannot format spatial depth");
    }
    if (!result_summary(result,
        "%d z-layers on white/black canvas, yellow elevation marker=%s, spatial_idx=%s",
        layers, REAPER_VOLT15_PALETTE_YELLOW, score)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 10U, "spatial canvas summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

/* 11 — Ticker Tape & Live Stream Strip. */
static ReaperVolt15Status run_ticker_stream(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    double speed = 48.0;
    char speed_text[32];
    if (!numeric_parameter(context, 48.0, &speed, error, 11U)) return error != NULL ? error->code : REAPER_VOLT15_INVALID_PARAMETER;
    if (speed < 5.0 || speed > 240.0) speed = 48.0;
    result->score = speed;
    if (!fixed_ascii(speed, 1U, speed_text, sizeof speed_text)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 11U, "cannot format ticker speed");
    }
    if (!result_summary(result,
        "Marquee stream speed=%s px/s, yellow alert banner=%s, frame_pacing=60fps",
        speed_text, REAPER_VOLT15_PALETTE_YELLOW)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 11U, "ticker summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

/* 12 — Split-Diff & Before/After Comparator. */
static ReaperVolt15Status run_diff_comparator(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    double delta = 18.5;
    double stability;
    char delta_text[32], stability_text[32];
    if (!numeric_parameter(context, 18.5, &delta, error, 12U)) return error != NULL ? error->code : REAPER_VOLT15_INVALID_PARAMETER;
    if (delta < 0.0) delta = -delta;
    if (delta > 100.0) delta = 100.0;
    stability = 100.0 - delta * 0.4;
    result->score = stability;
    if (!fixed_ascii(delta, 1U, delta_text, sizeof delta_text) ||
        !fixed_ascii(stability, 1U, stability_text, sizeof stability_text)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 12U, "cannot format diff metrics");
    }
    if (!result_summary(result,
        "Visual diff=%s%%, yellow highlight delta=%s, layout_stability=%s",
        delta_text, REAPER_VOLT15_PALETTE_YELLOW, stability_text)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 12U, "diff comparator summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

/* 13 — Accordion & Progressive Disclosure Stack. */
static ReaperVolt15Status run_disclosure_stack(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    int open_index = 2;
    double focus;
    char focus_text[32];
    if (!integer_parameter(context, 2, &open_index, error, 13U)) return error != NULL ? error->code : REAPER_VOLT15_INVALID_PARAMETER;
    if (open_index < 1 || open_index > 10) open_index = 2;
    focus = 82.0 + (double)(open_index % 4) * 4.0;
    result->score = focus;
    if (!fixed_ascii(focus, 1U, focus_text, sizeof focus_text)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 13U, "cannot format disclosure score");
    }
    if (!result_summary(result,
        "Expanded row #%d of 6, active indicator=%s, cognitive_load_score=%s",
        open_index, REAPER_VOLT15_PALETTE_YELLOW, focus_text)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 13U, "disclosure summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

/* 14 — Full-Bleed Poster & Editorial Cover. */
static ReaperVolt15Status run_poster_cover(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    double scale = 1.25;
    double impact;
    char scale_text[32], impact_text[32];
    if (!numeric_parameter(context, 1.25, &scale, error, 14U)) return error != NULL ? error->code : REAPER_VOLT15_INVALID_PARAMETER;
    if (scale < 0.8 || scale > 2.5) scale = 1.25;
    impact = scale * 72.0;
    if (impact > 100.0) impact = 100.0;
    result->score = impact;
    if (!fixed_ascii(scale, 2U, scale_text, sizeof scale_text) ||
        !fixed_ascii(impact, 1U, impact_text, sizeof impact_text)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 14U, "cannot format poster metrics");
    }
    if (!result_summary(result,
        "Poster type scale=%sx on %s ground with %s & %s blocks, impact=%s",
        scale_text, REAPER_VOLT15_PALETTE_BLACK, REAPER_VOLT15_PALETTE_YELLOW,
        REAPER_VOLT15_PALETTE_WHITE, impact_text)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 14U, "poster summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

/* 15 — Overview Matrix & Master Switchboard. */
static ReaperVolt15Status run_master_switchboard(
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    const char *mode = parameter(context)[0] != '\0' ? parameter(context) : "MATRIX";
    result->score = 96.0;
    if (!result_summary(result,
        "Switchboard mode=%s, active_modules=%u, palette=[%s, %s, %s]",
        mode, REAPER_VOLT15_MODULE_COUNT, REAPER_VOLT15_PALETTE_BLACK,
        REAPER_VOLT15_PALETTE_YELLOW, REAPER_VOLT15_PALETTE_WHITE)) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 15U, "switchboard summary exceeds result capacity");
    }
    return REAPER_VOLT15_OK;
}

static const Volt15Entry VOLT15_MODULES[REAPER_VOLT15_MODULE_COUNT] = {
    {{1U, "split-hero", "layout", "01. Split-Screen Hero", "Asymmetric Dual-Pane", "High-Contrast Display"}, run_split_hero},
    {{2U, "bento-grid", "telemetry", "02. Bento Telemetry Grid", "Modular Card Mosaic", "Dense KPI Cells"}, run_bento_grid},
    {{3U, "manifest-rail", "workflow", "03. Brutalist Manifest Rail", "Monospace Receipt Strip", "Tabular Ledger"}, run_manifest_rail},
    {{4U, "swiss-editorial", "typography", "04. Swiss Editorial Spread", "12-Column Baseline Grid", "Typographic Hierarchy"}, run_swiss_editorial},
    {{5U, "command-hud", "interaction", "05. Command Palette HUD", "Overlay Shortcut Shell", "Fast Action Filter"}, run_command_hud},
    {{6U, "param-sandbox", "interaction", "06. Parameter Sandbox", "Live Control Sliders", "Dynamic Response"}, run_parameter_sandbox},
    {{7U, "timeline-track", "planning", "07. Timeline Cadence Track", "Horizontal Milestone Rail", "Chronological Phases"}, run_timeline_track},
    {{8U, "compare-matrix", "analysis", "08. Comparison Matrix", "Weighted Criteria Table", "Option Scoring"}, run_comparison_matrix},
    {{9U, "inspector-rail", "inspection", "09. Inspector Drawer", "Right-Rail Token Inspector", "Live Spec Readout"}, run_inspector_drawer},
    {{10U, "spatial-canvas", "layout", "10. Spatial Canvas", "Layered Floating Cards", "Depth & Z-Index"}, run_spatial_canvas},
    {{11U, "ticker-stream", "stream", "11. Ticker Stream Strip", "Continuous Marquee Bar", "High-Speed Feed"}, run_ticker_stream},
    {{12U, "diff-comparator", "analysis", "12. Diff Comparator", "Before/After Layout Lens", "Delta Inspection"}, run_diff_comparator},
    {{13U, "disclosure-stack", "content", "13. Disclosure Stack", "Expandable Rule Rows", "Progressive Depth"}, run_disclosure_stack},
    {{14U, "poster-cover", "typography", "14. Poster Cover", "Oversized Typographic Sheet", "Exhibition Impact"}, run_poster_cover},
    {{15U, "switchboard", "orchestration", "15. Master Switchboard", "15-in-1 Control Hub", "Global Routing"}, run_master_switchboard}
};

void reaper_volt15_context_init(ReaperVolt15Context *context) {
    if (context == NULL) return;
    context->abi_version = REAPER_VOLT15_ABI_VERSION;
    context->struct_size = (uint32_t)sizeof *context;
    context->seed = 2026U;
    context->param = NULL;
}

size_t reaper_volt15_module_count(void) {
    return REAPER_VOLT15_MODULE_COUNT;
}

const ReaperVolt15Module *reaper_volt15_module_at(size_t index) {
    if (index >= REAPER_VOLT15_MODULE_COUNT) return NULL;
    return &VOLT15_MODULES[index].info;
}

const ReaperVolt15Module *reaper_volt15_find_id(uint32_t id) {
    if (id == 0U || id > REAPER_VOLT15_MODULE_COUNT) return NULL;
    return &VOLT15_MODULES[id - 1U].info;
}

const ReaperVolt15Module *reaper_volt15_find_slug(const char *slug) {
    if (slug == NULL || slug[0] == '\0') return NULL;
    for (size_t index = 0U; index < REAPER_VOLT15_MODULE_COUNT; ++index) {
        if (strcmp(VOLT15_MODULES[index].info.slug, slug) == 0) {
            return &VOLT15_MODULES[index].info;
        }
    }
    return NULL;
}

const ReaperVolt15Module *reaper_volt15_find_selector(const char *selector) {
    const char *cursor;
    uint32_t id = 0U;
    int digits_only = 1;
    if (selector == NULL || selector[0] == '\0') return NULL;
    for (cursor = selector; *cursor != '\0'; ++cursor) {
        if (*cursor < '0' || *cursor > '9') {
            digits_only = 0;
            break;
        }
    }
    if (digits_only != 0) {
        for (cursor = selector; *cursor != '\0'; ++cursor) {
            uint32_t digit = (uint32_t)(*cursor - '0');
            if (id > (UINT32_MAX - digit) / 10U) return NULL;
            id = id * 10U + digit;
        }
        return reaper_volt15_find_id(id);
    }
    return reaper_volt15_find_slug(selector);
}

int reaper_volt15_module_matches(
    const ReaperVolt15Module *module,
    const char *filter
) {
    if (module == NULL) return 0;
    if (filter == NULL || filter[0] == '\0') return 1;
    return contains_ascii_casefold(module->slug, filter) ||
           contains_ascii_casefold(module->category, filter) ||
           contains_ascii_casefold(module->title, filter) ||
           contains_ascii_casefold(module->archetype, filter) ||
           contains_ascii_casefold(module->accent_role, filter);
}

static ReaperVolt15Status validate_context(
    const ReaperVolt15Context *context,
    ReaperVolt15Error *error
) {
    if (context == NULL) {
        return fail(error, REAPER_VOLT15_INVALID_ARGUMENT, 0U, "execution context is required");
    }
    if (context->abi_version != REAPER_VOLT15_ABI_VERSION ||
        context->struct_size < (uint32_t)sizeof *context) {
        return fail(error, REAPER_VOLT15_ABI_MISMATCH, 0U,
                    "execution context ABI version or size is incompatible");
    }
    if (context->param != NULL && strlen(context->param) > REAPER_VOLT15_PARAM_MAX) {
        return fail(error, REAPER_VOLT15_INVALID_PARAMETER, 0U,
                    "parameter exceeds the 127-byte VOLT15 limit");
    }
    return REAPER_VOLT15_OK;
}

static ReaperVolt15Status execute_entry(
    const Volt15Entry *entry,
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    ReaperVolt15Result temporary;
    ReaperVolt15Status status;
    begin_result(&temporary, &entry->info);
    status = entry->run(context, &temporary, error);
    if (status != REAPER_VOLT15_OK) return status;
    status = finish_result(&temporary, error);
    if (status != REAPER_VOLT15_OK) return status;
    *result = temporary;
    return REAPER_VOLT15_OK;
}

ReaperVolt15Status reaper_volt15_execute(
    uint32_t module_id,
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    const ReaperVolt15Module *module;
    ReaperVolt15Status status;
    clear_error(error);
    if (result == NULL) {
        return fail(error, REAPER_VOLT15_INVALID_ARGUMENT, module_id, "result output is required");
    }
    status = validate_context(context, error);
    if (status != REAPER_VOLT15_OK) return status;
    module = reaper_volt15_find_id(module_id);
    if (module == NULL) {
        return fail(error, REAPER_VOLT15_NOT_FOUND, module_id, "unknown VOLT15 module ID");
    }
    return execute_entry(&VOLT15_MODULES[module_id - 1U], context, result, error);
}

ReaperVolt15Status reaper_volt15_execute_by_slug(
    const char *slug,
    const ReaperVolt15Context *context,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    const ReaperVolt15Module *module;
    ReaperVolt15Status status;
    clear_error(error);
    if (result == NULL || slug == NULL || slug[0] == '\0') {
        return fail(error, REAPER_VOLT15_INVALID_ARGUMENT, 0U,
                    "slug and result output are required");
    }
    status = validate_context(context, error);
    if (status != REAPER_VOLT15_OK) return status;
    module = reaper_volt15_find_slug(slug);
    if (module == NULL) {
        return fail(error, REAPER_VOLT15_NOT_FOUND, 0U, "unknown VOLT15 module slug");
    }
    return execute_entry(&VOLT15_MODULES[module->id - 1U], context, result, error);
}

ReaperVolt15Status reaper_volt15_execute_all(
    const char *filter,
    const ReaperVolt15Context *context,
    ReaperVolt15Result *results,
    size_t result_capacity,
    size_t *result_count,
    ReaperVolt15Error *error
) {
    ReaperVolt15Result temporary[REAPER_VOLT15_MODULE_COUNT];
    size_t selected = 0U;
    ReaperVolt15Status status;

    clear_error(error);
    if (result_count == NULL) {
        return fail(error, REAPER_VOLT15_INVALID_ARGUMENT, 0U, "result count output is required");
    }
    *result_count = 0U;
    status = validate_context(context, error);
    if (status != REAPER_VOLT15_OK) return status;
    if (filter != NULL && strlen(filter) > REAPER_VOLT15_FILTER_MAX) {
        return fail(error, REAPER_VOLT15_INVALID_ARGUMENT, 0U,
                    "module filter exceeds the 127-byte VOLT15 limit");
    }

    for (size_t index = 0U; index < REAPER_VOLT15_MODULE_COUNT; ++index) {
        if (reaper_volt15_module_matches(&VOLT15_MODULES[index].info, filter)) ++selected;
    }
    if (selected == 0U) return REAPER_VOLT15_OK;
    if (results == NULL || result_capacity < selected) {
        return fail(error, REAPER_VOLT15_CAPACITY, 0U,
                    "result array capacity is smaller than the selected module count");
    }

    selected = 0U;
    for (size_t index = 0U; index < REAPER_VOLT15_MODULE_COUNT; ++index) {
        const Volt15Entry *entry = &VOLT15_MODULES[index];
        if (!reaper_volt15_module_matches(&entry->info, filter)) continue;
        status = execute_entry(entry, context, &temporary[selected], error);
        if (status != REAPER_VOLT15_OK) return status;
        ++selected;
    }

    (void)memcpy(results, temporary, selected * sizeof temporary[0]);
    *result_count = selected;
    return REAPER_VOLT15_OK;
}

typedef struct {
    char *data;
    size_t capacity;
    size_t length;
    int failed;
} Volt15Writer;

static void writer_bytes(Volt15Writer *writer, const char *data, size_t length) {
    if (writer->failed != 0) return;
    if (length > SIZE_MAX - writer->length) {
        writer->failed = 1;
        return;
    }
    if (writer->data != NULL) {
        if (writer->length > writer->capacity ||
            length > writer->capacity - writer->length) {
            writer->failed = 1;
            return;
        }
        if (length != 0U) {
            (void)memcpy(writer->data + writer->length, data, length);
        }
    }
    writer->length += length;
}

static void writer_text(Volt15Writer *writer, const char *text) {
    writer_bytes(writer, text, strlen(text));
}

static void writer_format(Volt15Writer *writer, const char *format, ...) {
    char buffer[96];
    int written;
    va_list arguments;
    va_start(arguments, format);
    written = vsnprintf(buffer, sizeof buffer, format, arguments);
    va_end(arguments);
    if (written < 0 || (size_t)written >= sizeof buffer) {
        writer->failed = 1;
        return;
    }
    writer_bytes(writer, buffer, (size_t)written);
}

static void writer_fixed_score(Volt15Writer *writer, double score) {
    char number[32];
    if (!fixed_ascii(score, 2U, number, sizeof number)) {
        writer->failed = 1;
        return;
    }
    writer_text(writer, number);
}

static void writer_json_string(Volt15Writer *writer, const char *text) {
    static const char hex[] = "0123456789ABCDEF";
    writer_text(writer, "\"");
    for (const unsigned char *cursor = (const unsigned char *)text;
         *cursor != 0U && writer->failed == 0; ++cursor) {
        char escaped[6];
        switch (*cursor) {
        case '"': writer_text(writer, "\\\""); break;
        case '\\': writer_text(writer, "\\\\"); break;
        case '\b': writer_text(writer, "\\b"); break;
        case '\f': writer_text(writer, "\\f"); break;
        case '\n': writer_text(writer, "\\n"); break;
        case '\r': writer_text(writer, "\\r"); break;
        case '\t': writer_text(writer, "\\t"); break;
        default:
            if (*cursor < 0x20U) {
                escaped[0] = '\\';
                escaped[1] = 'u';
                escaped[2] = '0';
                escaped[3] = '0';
                escaped[4] = hex[*cursor >> 4U];
                escaped[5] = hex[*cursor & 0x0FU];
                writer_bytes(writer, escaped, sizeof escaped);
            } else {
                char value = (char)*cursor;
                writer_bytes(writer, &value, 1U);
            }
            break;
        }
    }
    writer_text(writer, "\"");
}

static void writer_html_text(Volt15Writer *writer, const char *text) {
    for (const unsigned char *cursor = (const unsigned char *)text;
         *cursor != 0U && writer->failed == 0; ++cursor) {
        switch (*cursor) {
        case '&': writer_text(writer, "&amp;"); break;
        case '<': writer_text(writer, "&lt;"); break;
        case '>': writer_text(writer, "&gt;"); break;
        case '"': writer_text(writer, "&quot;"); break;
        case '\'': writer_text(writer, "&#39;"); break;
        default: {
            char value = (char)*cursor;
            writer_bytes(writer, &value, 1U);
            break;
        }
        }
    }
}

static const ReaperVolt15Module *result_module(const ReaperVolt15Result *result) {
    const ReaperVolt15Module *module;
    if (result == NULL || result->abi_version != REAPER_VOLT15_ABI_VERSION ||
        result->struct_size < (uint32_t)sizeof *result || result->ok > 1U ||
        !isfinite(result->score) || result->score < -1000000.0 ||
        result->score > 1000000.0 ||
        memchr(result->title, '\0', sizeof result->title) == NULL ||
        memchr(result->archetype, '\0', sizeof result->archetype) == NULL ||
        memchr(result->summary, '\0', sizeof result->summary) == NULL) {
        return NULL;
    }
    module = reaper_volt15_find_id(result->module_id);
    if (module == NULL || strcmp(module->title, result->title) != 0 ||
        strcmp(module->archetype, result->archetype) != 0) {
        return NULL;
    }
    return module;
}

static int validate_results(
    const ReaperVolt15Result *results,
    size_t count,
    ReaperVolt15Error *error
) {
    if (count > REAPER_VOLT15_MODULE_COUNT || (count != 0U && results == NULL)) {
        (void)fail(error, REAPER_VOLT15_INVALID_ARGUMENT, 0U,
                   "valid result storage and no more than 15 results are required");
        return 0;
    }
    for (size_t index = 0U; index < count; ++index) {
        if (result_module(&results[index]) == NULL) {
            (void)fail(error, REAPER_VOLT15_INVALID_RESULT,
                       results[index].module_id, "report contains an invalid or forged result value");
            return 0;
        }
    }
    return 1;
}

static double average_score(const ReaperVolt15Result *results, size_t count) {
    double sum = 0.0;
    if (count == 0U) return 0.0;
    for (size_t index = 0U; index < count; ++index) sum += results[index].score;
    return sum / (double)count;
}

static void write_json_report(
    Volt15Writer *writer,
    const ReaperVolt15Result *results,
    size_t count
) {
    writer_text(writer, "{\"schema\":\"reaper.volt15.report/v1\",\"engine\":\"Reaper native C17\",");
    writer_text(writer, "\"palette\":{\"black\":\"" REAPER_VOLT15_PALETTE_BLACK
                        "\",\"yellow\":\"" REAPER_VOLT15_PALETTE_YELLOW
                        "\",\"white\":\"" REAPER_VOLT15_PALETTE_WHITE "\"},");
    writer_text(writer, "\"summary\":{\"selected\":");
    writer_format(writer, "%zu", count);
    writer_text(writer, ",\"passed\":");
    writer_format(writer, "%zu", count);
    writer_text(writer, ",\"failed\":0,\"average_score\":");
    writer_fixed_score(writer, average_score(results, count));
    writer_text(writer, "},\"runs\":[");
    for (size_t index = 0U; index < count; ++index) {
        const ReaperVolt15Result *result = &results[index];
        const ReaperVolt15Module *module = reaper_volt15_find_id(result->module_id);
        if (index != 0U) writer_text(writer, ",");
        writer_text(writer, "{\"id\":");
        writer_format(writer, "%u", (unsigned)result->module_id);
        writer_text(writer, ",\"slug\":");
        writer_json_string(writer, module->slug);
        writer_text(writer, ",\"category\":");
        writer_json_string(writer, module->category);
        writer_text(writer, ",\"title\":");
        writer_json_string(writer, result->title);
        writer_text(writer, ",\"archetype\":");
        writer_json_string(writer, result->archetype);
        writer_text(writer, ",\"accent_role\":");
        writer_json_string(writer, module->accent_role);
        writer_text(writer, ",\"score\":");
        writer_fixed_score(writer, result->score);
        writer_text(writer, ",\"ok\":");
        writer_text(writer, result->ok != 0U ? "true" : "false");
        writer_text(writer, ",\"summary\":");
        writer_json_string(writer, result->summary);
        writer_text(writer, "}");
    }
    writer_text(writer, "]}");
}

static void write_html_report(
    Volt15Writer *writer,
    const ReaperVolt15Result *results,
    size_t count
) {
    char average[32];
    if (!fixed_ascii(average_score(results, count), 2U, average, sizeof average)) {
        writer->failed = 1;
        return;
    }
    writer_text(writer,
        "<!doctype html><html lang=\"en\"><head><meta charset=\"utf-8\">"
        "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
        "<title>VOLT//15 — Reaper native backend report</title>"
        "<style>body{margin:0;padding:24px;background:" REAPER_VOLT15_PALETTE_BLACK
        ";color:" REAPER_VOLT15_PALETTE_WHITE
        ";font-family:ui-monospace,monospace}.card{border:2px solid "
        REAPER_VOLT15_PALETTE_YELLOW
        ";background:" REAPER_VOLT15_PALETTE_WHITE
        ";color:" REAPER_VOLT15_PALETTE_BLACK
        ";padding:16px;margin:0 0 12px}.badge{display:inline-block;background:"
        REAPER_VOLT15_PALETTE_YELLOW
        ";color:" REAPER_VOLT15_PALETTE_BLACK
        ";padding:2px 8px;font-weight:bold}.score{float:right;font-weight:bold}"
        "</style></head><body><h1>VOLT//15 / REAPER</h1><p>Selected: ");
    writer_format(writer, "%zu", count);
    writer_text(writer, " · Passed: ");
    writer_format(writer, "%zu", count);
    writer_text(writer, " · Average score: ");
    writer_text(writer, average);
    writer_text(writer, "</p>");
    for (size_t index = 0U; index < count; ++index) {
        const ReaperVolt15Result *result = &results[index];
        writer_text(writer, "<article class=\"card\"><span class=\"badge\">#");
        writer_format(writer, "%02u", (unsigned)result->module_id);
        writer_text(writer, "</span> <strong>");
        writer_html_text(writer, result->title);
        writer_text(writer, "</strong><span class=\"score\">");
        writer_fixed_score(writer, result->score);
        writer_text(writer, "</span><p>");
        writer_html_text(writer, result->summary);
        writer_text(writer, "</p></article>");
    }
    writer_text(writer, "</body></html>");
}

static ReaperVolt15Status render_report(
    int html,
    const ReaperVolt15Result *results,
    size_t count,
    char *output,
    size_t output_capacity,
    size_t *required_capacity,
    ReaperVolt15Error *error
) {
    Volt15Writer measure = {NULL, 0U, 0U, 0};
    Volt15Writer writer;
    clear_error(error);
    if (required_capacity == NULL) {
        return fail(error, REAPER_VOLT15_INVALID_ARGUMENT, 0U,
                    "required_capacity output is required");
    }
    *required_capacity = 0U;
    if (!validate_results(results, count, error)) return error != NULL ? error->code : REAPER_VOLT15_INVALID_RESULT;

    if (html != 0) write_html_report(&measure, results, count);
    else write_json_report(&measure, results, count);
    if (measure.failed != 0 || measure.length == SIZE_MAX) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 0U, "report size calculation failed");
    }
    *required_capacity = measure.length + 1U;
    if (output == NULL && output_capacity == 0U) return REAPER_VOLT15_OK;
    if (output == NULL || output_capacity < *required_capacity) {
        return fail(error, REAPER_VOLT15_CAPACITY, 0U,
                    "output buffer is smaller than the required report capacity");
    }

    writer.data = output;
    writer.capacity = *required_capacity - 1U;
    writer.length = 0U;
    writer.failed = 0;
    if (html != 0) write_html_report(&writer, results, count);
    else write_json_report(&writer, results, count);
    if (writer.failed != 0 || writer.length != measure.length) {
        return fail(error, REAPER_VOLT15_FORMAT_ERROR, 0U,
                    "report emission did not match its sizing pass");
    }
    output[writer.length] = '\0';
    return REAPER_VOLT15_OK;
}

ReaperVolt15Status reaper_volt15_render_json(
    const ReaperVolt15Result *results,
    size_t result_count,
    char *output,
    size_t output_capacity,
    size_t *required_capacity,
    ReaperVolt15Error *error
) {
    return render_report(0, results, result_count, output, output_capacity,
                         required_capacity, error);
}

ReaperVolt15Status reaper_volt15_render_html(
    const ReaperVolt15Result *results,
    size_t result_count,
    char *output,
    size_t output_capacity,
    size_t *required_capacity,
    ReaperVolt15Error *error
) {
    return render_report(1, results, result_count, output, output_capacity,
                         required_capacity, error);
}

const char *reaper_volt15_status_name(ReaperVolt15Status status) {
    switch (status) {
    case REAPER_VOLT15_OK: return "ok";
    case REAPER_VOLT15_INVALID_ARGUMENT: return "invalid-argument";
    case REAPER_VOLT15_ABI_MISMATCH: return "abi-mismatch";
    case REAPER_VOLT15_NOT_FOUND: return "not-found";
    case REAPER_VOLT15_INVALID_PARAMETER: return "invalid-parameter";
    case REAPER_VOLT15_CAPACITY: return "capacity";
    case REAPER_VOLT15_INVALID_RESULT: return "invalid-result";
    case REAPER_VOLT15_FORMAT_ERROR: return "format-error";
    case REAPER_VOLT15_EFFECT_DENIED: return "effect-denied";
    case REAPER_VOLT15_CAPABILITY_DENIED: return "capability-denied";
    case REAPER_VOLT15_TARGET_DENIED: return "target-denied";
    default: return "unknown";
    }
}
