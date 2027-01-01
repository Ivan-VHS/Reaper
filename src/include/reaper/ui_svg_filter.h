#ifndef REAPER_UI_SVG_FILTER_H
#define REAPER_UI_SVG_FILTER_H

#include "reaper/ui_filters.h"

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_UI_SVG_FILTER_MAX_BYTES 16384u

typedef enum {
    REAPER_UI_SVG_FILTER_OK = 0,
    REAPER_UI_SVG_FILTER_INVALID_ARGUMENT,
    REAPER_UI_SVG_FILTER_MALFORMED_XML,
    REAPER_UI_SVG_FILTER_EXTERNAL_CONTENT,
    REAPER_UI_SVG_FILTER_INVALID_REFERENCE,
    REAPER_UI_SVG_FILTER_UNSUPPORTED_ELEMENT,
    REAPER_UI_SVG_FILTER_CAPACITY_EXCEEDED
} ReaperUiSvgFilterResult;

/* Strict SVG filter primitive subset; shapes, paths and filter-region clipping
 * remain the caller's responsibility. No DTD, entities, scripts or external URLs. */
ReaperUiSvgFilterResult reaper_ui_svg_filter_parse(const char *markup,
                                                    size_t markup_bytes,
                                                    ReaperUiFilterGraph *out_graph);
const char *reaper_ui_svg_filter_result_name(ReaperUiSvgFilterResult result);

#ifdef __cplusplus
}
#endif
#endif
