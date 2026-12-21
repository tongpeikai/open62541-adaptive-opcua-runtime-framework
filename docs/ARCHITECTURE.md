# Adaptive OPC UA Runtime Framework

This extension is an opt-in, allocation-free runtime instrumentation layer for open62541 v1.5.11. `UA_AdaptiveRuntime` owns seven independent components: sampling hysteresis, bounded notification backpressure, session admission, round-robin fairness, reliability counters, fixed-bucket latency histograms, and a fixed-size diagnostic recorder. It does not alter negotiated OPC UA sampling parameters, sequence numbers, overflow encoding, or Publish lifetime semantics; applications call the narrow APIs at their corresponding server hooks.

The public interface is `include/open62541/adaptive_runtime.h`; implementation is `src/runtime/ua_adaptive_runtime.c`. The module is compiled into the library and remains inert unless an application instantiates and calls it. All counters are bounded or monotonic, hot-path updates are O(1), and the recorder overwrites oldest events with an explicit counter.

## Integration points

Sampling calls belong at the data-source sampling callback, backpressure at notification enqueue, admission at session creation/release, fairness before selecting a Publish response, reliability at subscription state transitions, histograms around service/sampling/queue/publish phases, and diagnostics at exceptional transitions.

## Compatibility

The API is C99-compatible and has no dependency beyond open62541 types. It preserves MPL-2.0 licensing and does not claim hard real-time behavior, certification, hardware validation, or protocol conformance beyond the upstream stack.
