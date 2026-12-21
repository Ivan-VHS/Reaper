#include "reaper/module_extensions.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void filename_tests(void) {
    ReaperExtensionName parsed;
    char quad[5];

    assert(reaper_ext_parse_filename("src/code.neka.rpr", &parsed));
    assert(parsed.is_rpr && parsed.recognized && parsed.is_composite);
    assert(strcmp(parsed.base_name, "code") == 0);
    assert(strcmp(parsed.suffix, "neka") == 0);
    assert(strcmp(parsed.part_a, "ne") == 0 && strcmp(parsed.part_b, "ka") == 0);
    assert(parsed.has_neuro && parsed.has_cascade && !parsed.has_compose);

    assert(reaper_ext_parse_filename("gain.NE.rpr", &parsed));
    assert(parsed.recognized && !parsed.is_composite && parsed.has_neuro);
    assert(strcmp(parsed.base_name, "gain") == 0);

    assert(reaper_ext_parse_filename("ordinary.rpr", &parsed));
    assert(parsed.is_rpr && !parsed.recognized);
    assert(strcmp(parsed.base_name, "ordinary") == 0);

    assert(reaper_ext_parse_filename("custom.zz.rpr", &parsed));
    assert(!parsed.recognized);
    assert(strcmp(parsed.base_name, "custom.zz") == 0);

    assert(!reaper_ext_parse_filename("file.txt", &parsed));
    assert(reaper_ext_compose_quad("NE", "ka", quad));
    assert(strcmp(quad, "neka") == 0);
    assert(!reaper_ext_compose_quad("xx", "ka", quad));
}

static void score_tests(void) {
    ReaperNeuroFeatures features = {0u, 1u, 1u, 1u, 1u};
    double score = reaper_ext_neuro_score(&features);
    assert(score > 0.60 && score <= 1.0);
    features.neuro_declarations = 0u;
    features.neuro_flows = 0u;
    features.neuro_parameters = 0u;
    features.explicit_markers = 0u;
    assert(reaper_ext_neuro_score(&features) == 0.0);
}

static void graph_tests(void) {
    ReaperExtensionGraph graph;
    uint16_t order[4];
    size_t count = 0u;

    reaper_ext_graph_init(&graph);
    assert(reaper_ext_graph_add_node(&graph, "stabilizer", 2u, NULL));
    assert(reaper_ext_graph_add_node(&graph, "input_gate", 1u, NULL));
    assert(reaper_ext_graph_add_node(&graph, "tail", 3u, NULL));
    assert(!reaper_ext_graph_add_node(&graph, "tail", 3u, NULL));
    assert(reaper_ext_graph_add_edge(&graph, "input_gate", "stabilizer"));
    assert(reaper_ext_graph_add_edge(&graph, "stabilizer", "tail"));
    assert(!reaper_ext_graph_add_edge(&graph, "tail", "tail"));
    assert(reaper_ext_graph_toposort(&graph, order, 4u, &count));
    assert(count == 3u);
    assert(strcmp(graph.nodes[order[0]].id, "input_gate") == 0);
    assert(strcmp(graph.nodes[order[1]].id, "stabilizer") == 0);
    assert(strcmp(graph.nodes[order[2]].id, "tail") == 0);

    assert(reaper_ext_graph_add_edge(&graph, "tail", "input_gate"));
    assert(!reaper_ext_graph_toposort(&graph, order, 4u, &count));
}

int main(void) {
    filename_tests();
    score_tests();
    graph_tests();
    puts("native module-extension tests: 3 groups passed");
    return 0;
}
