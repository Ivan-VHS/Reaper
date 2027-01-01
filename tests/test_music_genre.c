#include "reaper/music_genre.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *const dipset_source =
    "genre neo_dipset {\n"
    "  bpm_min: 86\n"
    "  bpm_max: 104\n"
    "  meter_numerator: 4\n"
    "  meter_denominator: 4\n"
    "  swing_min: 0.56\n"
    "  swing_max: 0.63\n"
    "  density_min: 0.45\n"
    "  density_max: 0.78\n"
    "  energy_min: 0.65\n"
    "  energy_max: 0.92\n"
    "  aggression: 0.72\n"
    "  brightness: 0.38\n"
    "  sample_affinity: 0.94\n"
    "  required_roles: 27\n"
    "  optional_roles: 100\n"
    "  seed: 40918\n"
    "}\n";

static void parse_and_accept_test(void)
{
    ReaperMusicGenreProfileV1 profile = {0};
    ReaperMusicGenreErrorV1 error;
    assert(reaper_music_genre_parse_v1(dipset_source, &profile, &error));
    assert(strcmp(profile.id, "neo_dipset") == 0);
    assert(profile.bpm_min == 86u && profile.bpm_max == 104u);
    assert(profile.seed == 40918u);
    assert(reaper_music_genre_accepts_v1(&profile, 93u, 0.58, 0.64, 0.82, 27u));
    assert(!reaper_music_genre_accepts_v1(&profile, 128u, 0.58, 0.64, 0.82, 27u));
    assert(!reaper_music_genre_accepts_v1(&profile, 93u, 0.58, 0.64, 0.82, 3u));
}

static void rejects_incomplete_and_duplicate_fields(void)
{
    ReaperMusicGenreProfileV1 profile = {0};
    ReaperMusicGenreErrorV1 error;
    assert(!reaper_music_genre_parse_v1("genre bad { bpm_min: 90 }", &profile, &error));
    assert(strstr(error.message, "16 required fields") != NULL);
    assert(!reaper_music_genre_parse_v1(
        "genre bad { bpm_min: 90 bpm_min: 90 }", &profile, &error));
    assert(strstr(error.message, "more than once") != NULL);
}

static void blend_and_distance_test(void)
{
    ReaperMusicGenreProfileV1 left = {0};
    ReaperMusicGenreProfileV1 right = {0};
    ReaperMusicGenreProfileV1 mixed = {0};
    ReaperMusicGenreErrorV1 error;
    assert(reaper_music_genre_parse_v1(dipset_source, &left, &error));
    assert(reaper_music_genre_parse_v1(dipset_source, &right, &error));
    (void)snprintf(right.id, sizeof right.id, "%s", "east_coast");
    right.bpm_min = 90u;
    right.bpm_max = 110u;
    right.swing_min = 0.54;
    right.swing_max = 0.60;
    right.aggression = 0.60;
    assert(reaper_music_genre_blend_v1(&left, &right, 0.7, 0.3,
                                      "neo_east", &mixed, &error));
    assert(strcmp(mixed.id, "neo_east") == 0);
    assert(mixed.bpm_min == 87u && mixed.bpm_max == 106u);
    assert(mixed.required_roles == (left.required_roles | right.required_roles));
    assert(reaper_music_genre_distance_v1(&left, &right) > 0.0);
    assert(reaper_music_genre_distance_v1(&left, &left) == 0.0);
}

static void rejects_invalid_constraints(void)
{
    ReaperMusicGenreProfileV1 profile = {0};
    ReaperMusicGenreErrorV1 error;
    assert(reaper_music_genre_parse_v1(dipset_source, &profile, &error));
    profile.swing_max = 1.2;
    assert(!reaper_music_genre_validate_v1(&profile, &error));
    profile.swing_max = 0.63;
    profile.optional_roles |= profile.required_roles;
    assert(!reaper_music_genre_validate_v1(&profile, &error));
    profile.optional_roles = 0u;
    profile.required_roles = UINT32_C(1) << 12;
    assert(!reaper_music_genre_validate_v1(&profile, &error));
    profile.required_roles = 27u;
    profile.meter_denominator = 3u;
    assert(!reaper_music_genre_validate_v1(&profile, &error));
    profile.meter_denominator = 4u;
    (void)snprintf(profile.id, sizeof profile.id, "%s", "bad id");
    assert(!reaper_music_genre_validate_v1(&profile, &error));
}

int main(void)
{
    parse_and_accept_test();
    rejects_incomplete_and_duplicate_fields();
    blend_and_distance_test();
    rejects_invalid_constraints();
    puts("native music genre tests: 4 groups passed");
    return 0;
}
