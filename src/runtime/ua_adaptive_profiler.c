#include <open62541/adaptive_runtime.h>
void UA_AdaptiveRuntime_recordLatency(UA_AdaptiveHistogram *h, uint64_t value) {
    uint32_t b = 0; uint64_t x = value;
    if(!h->count) h->min = value;
    if(value < h->min) h->min = value;
    if(value > h->max) h->max = value;
    h->count++; h->sum += value;
    while(x > 1 && b < UA_ADAPTIVE_HISTOGRAM_BUCKETS - 1) { x >>= 1; b++; }
    h->buckets[b]++;
}
uint64_t UA_AdaptiveRuntime_percentile(const UA_AdaptiveHistogram *h, uint32_t p) {
    uint64_t want = (h->count * p + 99) / 100, seen = 0;
    if(!h->count) return 0;
    for(uint32_t i = 0; i < UA_ADAPTIVE_HISTOGRAM_BUCKETS; i++) {
        seen += h->buckets[i]; if(seen >= want) return i ? ((uint64_t)1 << i) : 0;
    }
    return h->max;
}
