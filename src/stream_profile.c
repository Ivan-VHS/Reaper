#include "reaper/stream_profile.h"
#include "reaper/source_extension.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *source;
    const ReaperTokenArray *tokens;
    size_t position;
    ReaperStreamError *error;
} StreamParser;
#include "stream_profile_part1.inc"
#include "stream_profile_part2.inc"
#include "stream_profile_part3.inc"
#include "stream_profile_part4.inc"
#include "stream_profile_part5.inc"
