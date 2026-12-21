#include <open62541/adaptive_runtime.h>
#include <stdio.h>
void UA_AdaptiveRuntime_recordEvent(UA_AdaptiveDiagnosticRecorder *r, uint64_t timestamp,
                                    uint32_t kind, uint64_t value) {
    r->events[r->next] = (UA_AdaptiveDiagnosticEvent){timestamp, kind, value};
    r->next = (r->next + 1) % UA_ADAPTIVE_DIAGNOSTIC_CAPACITY;
    if(r->count < UA_ADAPTIVE_DIAGNOSTIC_CAPACITY) r->count++; else r->overwritten++;
}

size_t UA_AdaptiveRuntime_exportJson(const UA_AdaptiveRuntime *r, char *buffer, size_t capacity) {
    if(!buffer || capacity == 0) return 0;
    double sum = 0.0, sumsq = 0.0;
    uint32_t participants = r->fairness.max_participants > 16 ? 16 : r->fairness.max_participants;
    for(uint32_t i = 0; i < participants; i++) {
        sum += r->fairness.dispatches[i];
        sumsq += (double)r->fairness.dispatches[i] * r->fairness.dispatches[i];
    }
    double jain = (participants && sumsq > 0.0) ? (sum * sum) / (participants * sumsq) : 0.0;
    int n = snprintf(buffer, capacity,
        "{\"sessions\":{\"used\":%u,\"admitted\":%u,\"rejected\":%u},"
        "\"notifications\":{\"accepted\":%u,\"rejected\":%u,\"depth\":%u},"
        "\"reliability\":{\"notifications\":%u,\"dropped\":%u,\"reconnects\":%u},"
        "\"publish_latency\":{\"count\":%llu,\"p50\":%llu,\"p95\":%llu,\"p99\":%llu},"
        "\"diagnostics\":{\"count\":%u,\"overwritten\":%llu},"
        "\"fairness\":{\"participants\":%u,\"dispatched\":%u,\"max_wait\":%u,\"jain\":%.6f}}",
        r->sessions.used, r->sessions.admitted, r->sessions.rejected,
        r->backpressure.accepted, r->backpressure.rejected, r->backpressure.queue_depth,
        r->reliability.notifications, r->reliability.dropped, r->reliability.reconnects,
        (unsigned long long)r->publish.count,
        (unsigned long long)UA_AdaptiveRuntime_percentile(&r->publish, 50),
        (unsigned long long)UA_AdaptiveRuntime_percentile(&r->publish, 95),
        (unsigned long long)UA_AdaptiveRuntime_percentile(&r->publish, 99),
        r->diagnostics.count, (unsigned long long)r->diagnostics.overwritten,
        r->fairness.max_participants, r->fairness.dispatched, r->fairness.max_wait, jain);
    if(n < 0) return 0;
    if((size_t)n >= capacity) return capacity - 1;
    return (size_t)n;
}
