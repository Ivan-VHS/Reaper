#ifndef REAPER_MUSIC_GENRE_H
#define REAPER_MUSIC_GENRE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_MUSIC_GENRE_ABI_V1 1u
#define REAPER_MUSIC_GENRE_ID_CAPACITY 64u

enum {
    REAPER_MUSIC_ROLE_KICK = 1u << 0,
    REAPER_MUSIC_ROLE_SNARE = 1u << 1,
    REAPER_MUSIC_ROLE_HAT = 1u << 2,
    REAPER_MUSIC_ROLE_BASS = 1u << 3,
    REAPER_MUSIC_ROLE_SAMPLE = 1u << 4,
    REAPER_MUSIC_ROLE_PAD = 1u << 5,
    REAPER_MUSIC_ROLE_LEAD = 1u << 6,
    REAPER_MUSIC_ROLE_FX = 1u << 7
};

typedef struct {
    char id[REAPER_MUSIC_GENRE_ID_CAPACITY];
    uint32_t bpm_min;
    uint32_t bpm_max;
    uint32_t meter_numerator;
    uint32_t meter_denominator;
    double swing_min;
    double swing_max;
    double density_min;
    double density_max;
    double energy_min;
    double energy_max;
    double aggression;
    double brightness;
    double sample_affinity;
    uint32_t required_roles;
    uint32_t optional_roles;
    uint64_t seed;
} ReaperMusicGenreProfileV1;

typedef struct {
    size_t line;
    size_t column;
    char message[192];
} ReaperMusicGenreErrorV1;

/*
 * Parse one bounded genre declaration:
 * genre name { bpm_min: 86 ... seed: 40918 }
 *
 * All 16 fields are required exactly once. The parser uses Reaper's UTF-8
 * lexer and does not execute code or access audio devices.
 */
int reaper_music_genre_parse_v1(
    const char *source,
    ReaperMusicGenreProfileV1 *profile,
    ReaperMusicGenreErrorV1 *error
);

int reaper_music_genre_validate_v1(
    const ReaperMusicGenreProfileV1 *profile,
    ReaperMusicGenreErrorV1 *error
);

/* Returns 1 when the supplied musical facts satisfy the profile contract. */
int reaper_music_genre_accepts_v1(
    const ReaperMusicGenreProfileV1 *profile,
    uint32_t bpm,
    double swing,
    double density,
    double energy,
    uint32_t present_roles
);

/* Weighted, deterministic blend. Time signatures must match in v1. */
int reaper_music_genre_blend_v1(
    const ReaperMusicGenreProfileV1 *left,
    const ReaperMusicGenreProfileV1 *right,
    double left_weight,
    double right_weight,
    const char *output_id,
    ReaperMusicGenreProfileV1 *output,
    ReaperMusicGenreErrorV1 *error
);

/* Normalized distance in [0, 1] between two genre profiles; NAN on invalid input. */
double reaper_music_genre_distance_v1(
    const ReaperMusicGenreProfileV1 *left,
    const ReaperMusicGenreProfileV1 *right
);

#ifdef __cplusplus
}
#endif

#endif
