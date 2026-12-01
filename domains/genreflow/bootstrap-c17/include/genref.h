#ifndef GENREF_H
#define GENREF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define GF_NAME_MAX 64
#define GF_PATH_MAX 512
#define GF_MAX_SECTIONS 128
#define GF_MAX_EVENTS 262144
#define GF_PPQ 480

/* Source locations are preserved through parsing and diagnostics. */
typedef struct {
    unsigned line;
    unsigned column;
} GfLocation;

typedef enum {
    GF_ROLE_KICK   = 1u << 0,
    GF_ROLE_SNARE  = 1u << 1,
    GF_ROLE_HAT    = 1u << 2,
    GF_ROLE_BASS   = 1u << 3,
    GF_ROLE_SAMPLE = 1u << 4,
    GF_ROLE_LEAD   = 1u << 5
} GfRole;

typedef struct {
    char name[GF_NAME_MAX];
    double tempo_min, tempo_max;
    double swing_min, swing_max;
    double density_min, density_max;
    double energy_min, energy_max;
    unsigned meter_num, meter_den;
    unsigned roles;
    GfLocation location;
} GfGenre;

typedef struct {
    char name[GF_NAME_MAX];
    unsigned bars;
    double density;
    double energy;
    GfLocation location;
} GfSection;

typedef struct {
    char title[GF_NAME_MAX * 2];
    char genre_name[GF_NAME_MAX];
    double tempo;
    double swing;
    unsigned meter_num, meter_den;
    unsigned long long seed;
    int root_pc;
    bool minor_mode;
    GfSection sections[GF_MAX_SECTIONS];
    size_t section_count;
    GfLocation location;
} GfComposition;

typedef struct {
    GfGenre genre;
    GfComposition composition;
} GfProgram;

typedef enum {
    GF_EVENT_NOTE_OFF = 0,
    GF_EVENT_NOTE_ON = 1
} GfEventKind;

typedef struct {
    uint64_t tick;
    uint8_t kind;
    uint8_t channel;
    uint8_t pitch;
    uint8_t velocity;
} GfEvent;

typedef struct {
    GfEvent *items;
    size_t count;
    size_t capacity;
} GfEventList;

void gf_error(const char *path, GfLocation loc, const char *format, ...);
int gf_parse_file(const char *path, GfProgram *program);
int gf_validate(const char *path, const GfProgram *program);
int gf_generate(const GfProgram *program, GfEventList *events);
void gf_events_free(GfEventList *events);
int gf_write_mir(FILE *out, const GfProgram *program, const GfEventList *events);
int gf_write_midi(const char *path, const GfProgram *program, const GfEventList *events);

#endif
