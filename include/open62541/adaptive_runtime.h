/* Adaptive OPC UA Runtime Framework - MPL-2.0 compatible extension. */
#ifndef UA_ADAPTIVE_RUNTIME_H_
#define UA_ADAPTIVE_RUNTIME_H_
#include <open62541/types.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define UA_ADAPTIVE_HISTOGRAM_BUCKETS 32
#define UA_ADAPTIVE_DIAGNOSTIC_CAPACITY 64
typedef struct { uint64_t count, sum, min, max; uint64_t buckets[UA_ADAPTIVE_HISTOGRAM_BUCKETS]; } UA_AdaptiveHistogram;
typedef struct { uint64_t timestamp, kind, value; } UA_AdaptiveDiagnosticEvent;
typedef struct { UA_AdaptiveDiagnosticEvent events[UA_ADAPTIVE_DIAGNOSTIC_CAPACITY]; uint32_t next, count; uint64_t overwritten; } UA_AdaptiveDiagnosticRecorder;
typedef struct { uint32_t low_watermark, high_watermark, queue_depth; uint32_t accepted, rejected, overflowed; } UA_AdaptiveBackpressure;
typedef struct { uint32_t budget, used, admitted, released, rejected; } UA_AdaptiveSessionGovernor;
typedef struct { uint32_t samples, notifications, dropped, reconnects, expirations, retransmits; } UA_AdaptiveReliability;
typedef struct { uint32_t interval_ms, min_interval_ms, max_interval_ms, stable_ticks, samples; } UA_AdaptiveSamplingGovernor;
typedef struct { uint32_t cursor, participants, max_participants, dispatched, max_wait, dispatches[16], wait[16]; } UA_AdaptiveFairnessScheduler;
/* Always-on, allocation-free test observation. It is independent of the
 * Adaptive Runtime feature switch and does not affect protocol behavior. */
typedef struct { uint32_t notification_queue_peak, publish_dispatches, max_publish_participants; } UA_RuntimeObservation;
typedef struct { UA_AdaptiveHistogram service, sampling, queue, publish; UA_AdaptiveDiagnosticRecorder diagnostics; UA_AdaptiveBackpressure backpressure; UA_AdaptiveSessionGovernor sessions; UA_AdaptiveReliability reliability; UA_AdaptiveSamplingGovernor sampling_governor; UA_AdaptiveFairnessScheduler fairness; } UA_AdaptiveRuntime;
void UA_AdaptiveRuntime_init(UA_AdaptiveRuntime *r);
/* Record monotonic-clock ticks. For open62541 UA_DateTime values one tick is
 * 100 ns; buckets are powers of two and percentile values are estimates. */
void UA_AdaptiveRuntime_recordLatency(UA_AdaptiveHistogram *h, uint64_t ticks);
uint64_t UA_AdaptiveRuntime_percentile(const UA_AdaptiveHistogram *h, uint32_t percentile);
void UA_AdaptiveRuntime_recordEvent(UA_AdaptiveDiagnosticRecorder *r, uint64_t timestamp, uint32_t kind, uint64_t value);
size_t UA_AdaptiveRuntime_exportJson(const UA_AdaptiveRuntime *r, char *buffer, size_t capacity);
void UA_AdaptiveRuntime_backpressure(UA_AdaptiveBackpressure *b, uint32_t depth);
void UA_AdaptiveRuntime_reliabilityNote(UA_AdaptiveReliability *r, uint32_t kind);
int UA_AdaptiveRuntime_admitSession(UA_AdaptiveSessionGovernor *g);
void UA_AdaptiveRuntime_releaseSession(UA_AdaptiveSessionGovernor *g);
uint32_t UA_AdaptiveRuntime_updateSampling(UA_AdaptiveSamplingGovernor *g, uint32_t queue_depth, uint32_t load_percent);
uint32_t UA_AdaptiveRuntime_nextFair(UA_AdaptiveFairnessScheduler *s);
#ifdef __cplusplus
}
#endif
#endif
