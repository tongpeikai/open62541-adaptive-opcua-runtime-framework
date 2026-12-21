#include <open62541/adaptive_runtime.h>
void UA_AdaptiveRuntime_backpressure(UA_AdaptiveBackpressure *b, uint32_t depth) {
    b->queue_depth = depth;
    if(depth >= b->high_watermark) b->rejected++;
    else b->accepted++;
}
