#!/usr/bin/env bash
set -euo pipefail

OUT_DIR="${OUT_DIR:-/output}"
DC_CFG="${DC_CFG:-64:8:64}"
CACHE_LBL="${CACHE_LBL:-32K (64:8:64)}"

mkdir -p "${OUT_DIR}"

cd /app/mess
/app/sim/sc_spike ./ptr_chase_rv "${OUT_DIR}/cache_misses.log" "${DC_CFG}"

python3 /app/sim/plot_histogram.py \
    "${OUT_DIR}/cache_misses.log" \
    "${OUT_DIR}/inter_cache_miss_histogram.png" \
    "${CACHE_LBL}"

echo "[Repro] Done. Outputs written to ${OUT_DIR}:"
ls -lh "${OUT_DIR}/cache_misses.log" "${OUT_DIR}/inter_cache_miss_histogram.png"
