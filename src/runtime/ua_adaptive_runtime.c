#include <open62541/adaptive_runtime.h>
#include <string.h>
void UA_AdaptiveRuntime_init(UA_AdaptiveRuntime *r) {
    memset(r, 0, sizeof(*r));
    r->backpressure.low_watermark = 8;
    r->backpressure.high_watermark = 32;
    r->sampling_governor.min_interval_ms = 10;
    r->sampling_governor.max_interval_ms = 10000;
    r->sampling_governor.interval_ms = 100;
    r->sessions.budget = 64;
}
