# Experiments

The repository snapshot has no Git metadata and no pre-existing benchmark harness. The included smoke benchmark executes the same localhost Client/Server integration three times in Adaptive ON and OFF builds. Raw timing comparison is in `benchmarks/baseline_comparison.json`; Adaptive snapshots are in `benchmarks/adaptive_snapshots.jsonl` and baseline timing is in `benchmarks/baseline.csv`. Publish histogram values are power-of-two bucket estimates in the framework's monotonic-clock tick units (open62541 `UA_DateTime`, 100 ns), not wire timestamps.

The reported 30.32% wall-clock difference is not isolated processing overhead: the test deliberately includes 5.3 seconds of waits and the ON run exercises three Session rejections while the OFF run admits those clients. It is retained as a negative/limited result rather than presented as a performance regression or optimization claim.

The final same-operation observation comparison is in `benchmarks/observed_comparison.json`. The always-on observation point measured queue peak `2` and maximum concurrent Subscription participants `2` in all six runs. Mean process RSS was `6634.67 KB` (ON) versus `6938.67 KB` (OFF); these are runtime peak RSS values, not the approximately 45 MB/39 MB build-directory sizes. Publish dispatch observations were `27` (ON) and `23` (OFF). The RSS difference is small and not treated as an optimization claim.

Suggested command after configuration:

```text
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
sh benchmarks/run_adaptive_benchmark.sh build-adaptive-final/bin/tests/check_adaptive_runtime
```

Negative results and disabled-feature behavior are part of the acceptance record; fabricated values are prohibited. Full queue, fairness and publish-latency experiments remain future work because the current smoke harness does not create a Subscription.
