#include <open62541/adaptive_runtime.h>
int UA_AdaptiveRuntime_admitSession(UA_AdaptiveSessionGovernor *g) {
    if(g->used >= g->budget) { g->rejected++; return 0; }
    g->used++; g->admitted++; return 1;
}
void UA_AdaptiveRuntime_releaseSession(UA_AdaptiveSessionGovernor *g) {
    if(g->used) { g->used--; g->released++; }
}
