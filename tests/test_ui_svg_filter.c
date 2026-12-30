#include "reaper/ui_svg_filter.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const char *valid = "<filter id=\"soft\"><feGaussianBlur in=\"SourceGraphic\" stdDeviation=\"1 1.5\" result=\"blur\"/><feOffset in=\"blur\" dx=\"1\" dy=\"-1\" result=\"shift\"/></filter>";
    const char *external = "<!DOCTYPE filter [<!ENTITY x SYSTEM 'file:///etc/passwd'>]><filter/>";
    const char *bad_ref = "<filter><feOffset in=\"missing\" dx=\"1\"/></filter>";
    const char *composite =
        "<filter><feFlood flood-color=\"#FFFFFF\" result=\"white\"/>"
        "<feComposite in=\"white\" in2=\"SourceGraphic\" operator=\"over\" result=\"merged\"/></filter>";
    ReaperUiFilterGraph graph;
    assert(reaper_ui_svg_filter_parse(valid, strlen(valid), &graph) == REAPER_UI_SVG_FILTER_OK);
    assert(graph.count == 2u);
    assert(reaper_ui_svg_filter_parse(composite, strlen(composite), &graph) == REAPER_UI_SVG_FILTER_OK);
    assert(graph.count == 2u && graph.nodes[1].input_b == -1);
    assert(reaper_ui_svg_filter_parse(external, strlen(external), &graph) == REAPER_UI_SVG_FILTER_EXTERNAL_CONTENT);
    assert(reaper_ui_svg_filter_parse(bad_ref, strlen(bad_ref), &graph) == REAPER_UI_SVG_FILTER_INVALID_REFERENCE);
    puts("Reaper SVG filter parser tests passed.");
    return 0;
}
