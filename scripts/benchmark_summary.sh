#!/usr/bin/env bash
set -euo pipefail

shopt -s nullglob
files=(benchmarks/run_*.csv)

if [[ ${#files[@]} -eq 0 ]]; then
  if [[ -f benchmarks/latest.csv ]]; then
    files=(benchmarks/latest.csv)
  else
    echo "No benchmark run files found. Expected files like benchmarks/run_YYYYMMDD_HHMMSS.csv"
    exit 1
  fi
fi

tmp_dir=$(mktemp -d)
trap 'rm -rf "$tmp_dir"' EXIT

declare -A build_avg_files
declare -A build_p95_files
declare -A build_runs
declare -A build_latest_epoch
declare -A file_build_key

for f in "${files[@]}"; do
  status=$(awk -F, '$1=="summary" && $2=="status" {print $3}' "$f" | tail -n 1)
  if [[ "$status" != "completed" ]]; then
    continue
  fi

  avg=$(awk -F, '$1=="summary" && $2=="avg_fps" {print $3}' "$f" | tail -n 1)
  p95=$(awk -F, '$1=="summary" && $2=="p95_frametime_ms" {print $3}' "$f" | tail -n 1)
  build_variant=$(awk -F, '$1=="summary" && $2=="build_variant" {print $3}' "$f" | tail -n 1)
  build_hash=$(awk -F, '$1=="summary" && $2=="build_binary_sha256" {print $3}' "$f" | tail -n 1)
  if [[ -z "$build_hash" ]]; then
    build_hash=$(awk -F, '$1=="summary" && $2=="build_git_hash" {print $3}' "$f" | tail -n 1)
  fi
  if [[ -z "$build_variant" ]]; then
    build_variant="unknown"
  fi
  if [[ -z "$build_hash" ]]; then
    build_hash="unknown"
  fi
  build_key="${build_variant}@${build_hash}"
  build_safe=$(printf "%s" "$build_key" | tr -c 'A-Za-z0-9_.@-' '_')
  epoch=$(stat -c %Y "$f" 2>/dev/null || echo 0)

  if [[ -z "${build_avg_files[$build_key]+x}" ]]; then
    build_avg_files[$build_key]="$tmp_dir/${build_safe}.avg.txt"
    build_p95_files[$build_key]="$tmp_dir/${build_safe}.p95.txt"
    build_latest_epoch[$build_key]="$epoch"
  elif (( epoch > ${build_latest_epoch[$build_key]:-0} )); then
    build_latest_epoch[$build_key]="$epoch"
  fi

  if [[ -n "$avg" && -n "$p95" ]]; then
    echo "$avg" >> "${build_avg_files[$build_key]}"
    echo "$p95" >> "${build_p95_files[$build_key]}"
    build_runs[$build_key]=$(( ${build_runs[$build_key]:-0} + 1 ))
    file_build_key[$f]="$build_key"
  fi
done

if [[ ${#build_runs[@]} -eq 0 ]]; then
  echo "No completed benchmark runs found in benchmark CSV files"
  exit 1
fi

calc_stats() {
  local file="$1"
  sort -n "$file" > "$file.sorted"
  awk '
  {
    vals[NR] = $1
    sum += $1
  }
  END {
    if (NR == 0) {
      exit 1
    }
    n = NR
    min = vals[1]
    max = vals[n]
    mean = sum / n

    if (n % 2 == 1) {
      median = vals[(n + 1) / 2]
    } else {
      median = (vals[n / 2] + vals[n / 2 + 1]) / 2.0
    }

    spread_pct = (median != 0.0) ? ((max - min) / median) * 100.0 : 0.0
    printf("%d %.6f %.6f %.6f %.6f %.6f\n", n, min, median, max, mean, spread_pct)
  }
  ' "$file.sorted"
}

print_table() {
  local title="$1"
  local local_avg_file="$2"
  local local_p95_file="$3"
  local local_avg_min local_avg_median local_avg_max local_avg_mean local_avg_spread
  local local_p95_min local_p95_median local_p95_max local_p95_mean local_p95_spread

  read -r _ local_avg_min local_avg_median local_avg_max local_avg_mean local_avg_spread <<< "$(calc_stats "$local_avg_file")"
  read -r _ local_p95_min local_p95_median local_p95_max local_p95_mean local_p95_spread <<< "$(calc_stats "$local_p95_file")"

  echo "$title"
  printf "%-24s %-12s %-12s %-12s %-12s %-12s\n" "Metric" "Min" "Median" "Max" "Mean" "Spread%"
  printf "%-24s %-12.3f %-12.3f %-12.3f %-12.3f %-12.2f\n" "avg_fps" "$local_avg_min" "$local_avg_median" "$local_avg_max" "$local_avg_mean" "$local_avg_spread"
  printf "%-24s %-12.3f %-12.3f %-12.3f %-12.3f %-12.2f\n" "p95_frametime_ms" "$local_p95_min" "$local_p95_median" "$local_p95_max" "$local_p95_mean" "$local_p95_spread"
}

mapfile -t recent_keys < <(
  for key in "${!build_runs[@]}"; do
    printf "%s\t%s\n" "${build_latest_epoch[$key]:-0}" "$key"
  done | sort -rn | head -n 3 | awk -F'\t' '{print $2}'
)

mapfile -t keep_keys < <(
  for key in "${!build_runs[@]}"; do
    printf "%s\t%s\n" "${build_latest_epoch[$key]:-0}" "$key"
  done | sort -rn | head -n 5 | awk -F'\t' '{print $2}'
)

echo "Benchmark summary by build group (3 most recent groups):"
for key in "${recent_keys[@]}"; do
  if [[ -z "$key" ]]; then
    continue
  fi

  epoch="${build_latest_epoch[$key]:-0}"
  if [[ "$epoch" -gt 0 ]]; then
    latest_human=$(date -d "@$epoch" '+%Y-%m-%d %H:%M:%S')
  else
    latest_human="unknown"
  fi

  echo
  print_table \
    "Build: $key (runs: ${build_runs[$key]}, latest: $latest_human)" \
    "${build_avg_files[$key]}" \
    "${build_p95_files[$key]}"

  read -r _ _ local_avg_median _ _ local_avg_spread <<< "$(calc_stats "${build_avg_files[$key]}")"
  if awk "BEGIN { exit !($local_avg_spread <= 3.0) }"; then
    echo "Stability gate: PASS (avg_fps spread <= 3%)"
  else
    echo "Stability gate: WARN (avg_fps spread > 3%; run additional benchmarks)"
  fi
done

declare -A keep_key_set
for key in "${keep_keys[@]}"; do
  if [[ -n "$key" ]]; then
    keep_key_set[$key]=1
  fi
done

delete_count=0
for f in "${!file_build_key[@]}"; do
  key="${file_build_key[$f]}"
  if [[ -z "${keep_key_set[$key]+x}" ]]; then
    rm -f "$f"
    delete_count=$((delete_count + 1))
  fi
done

echo
echo "Cleanup: removed $delete_count benchmark file(s) from groups outside the 5 most recent groups."
