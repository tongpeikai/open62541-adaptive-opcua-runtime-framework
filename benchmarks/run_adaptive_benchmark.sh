#!/usr/bin/env bash
set -eu
exe="${1:-build-adaptive-final/bin/tests/check_adaptive_runtime}"
out="${2:-benchmarks/results.csv}"
mkdir -p "$(dirname "$out")"
printf 'run,elapsed_ms,rss_kb,status\n' > "$out"
snapshot_out="${out%.csv}_snapshots.jsonl"
: > "$snapshot_out"
for run in 1 2 3; do
  start=$(date +%s%N)
  time_file=$(mktemp)
  output=$(/usr/bin/time -f '%M' -o "$time_file" "$exe" 2>/dev/null)
  end=$(date +%s%N)
  elapsed=$(( (end-start)/1000000 ))
  rss=$(tr -d '[:space:]' < "$time_file")
  rm -f "$time_file"
  printf '%s,%s,%s,pass\n' "$run" "$elapsed" "$rss" >> "$out"
  snapshot=$(printf '%s\n' "$output" | sed -n 's/^adaptive_runtime_snapshot=//p')
  if [ -z "$snapshot" ]; then snapshot=null; fi
  observation=$(printf '%s\n' "$output" | sed -n 's/^runtime_observation=//p')
  if [ -z "$observation" ]; then observation=null; fi
  printf '{"run":%s,"elapsed_ms":%s,"rss_kb":%s,"snapshot":%s,"observation":%s}\n' "$run" "$elapsed" "$rss" "$snapshot" "$observation" >> "$snapshot_out"
done
printf '{"benchmark":"localhost_client_server_smoke","repetitions":3,"results":[' > benchmarks/results.json
awk -F, 'NR>1 { if(n++) printf ","; printf "{\"run\":%s,\"elapsed_ms\":%s,\"status\":\"%s\"}", $1,$2,$3 } END { print "]}" }' "$out" >> benchmarks/results.json
