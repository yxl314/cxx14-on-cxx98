#!/usr/bin/env bash
# 8 配置全矩阵：MSVC × {Debug,O1,O2,O3} × {x64,Win32}（串行，逐配置落 results）。
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
JOBS="${CXX14_WIN_JOBS:-4}"
export CXX14_WIN_JOBS="$JOBS"
echo "[matrix-win-all] jobs=$JOBS start=$(date +%H:%M:%S)"
for ARCH in x64 Win32; do
  for CFG in Debug O1 O2 O3; do
    echo "===== $CFG $ARCH ====="
    ./run_win11.sh "win11-${CFG}-${ARCH}" "$CFG" "$ARCH"
  done
done
echo "[matrix-win-all] done=$(date +%H:%M:%S)"
