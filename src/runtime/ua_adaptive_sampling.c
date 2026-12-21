#include <open62541/adaptive_runtime.h>
uint32_t UA_AdaptiveRuntime_updateSampling(UA_AdaptiveSamplingGovernor *g,
                                           uint32_t queue_depth, uint32_t load_percent) {
    if(queue_depth > 32 || load_percent > 80) { g->interval_ms *= 2; g->stable_ticks = 0; }
    else if(queue_depth < 8 && load_percent < 40 && ++g->stable_ticks >= 3) {
        g->interval_ms = g->interval_ms > 2 ? g->interval_ms / 2 : 1; g->stable_ticks = 0;
    }
    if(g->interval_ms < g->min_interval_ms) g->interval_ms = g->min_interval_ms;
    if(g->interval_ms > g->max_interval_ms) g->interval_ms = g->max_interval_ms;
    g->samples++;
    return g->interval_ms;
}
