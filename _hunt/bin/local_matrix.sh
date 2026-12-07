#!/bin/bash
# usage: local_matrix.sh <label> <cc> <cxx> <cxxflags> [extra cmake args...]
set -uo pipefail
LABEL="$1"; CC="$2"; CXX="$3"; FLAGS="$4"; shift 4 || true
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$REPO/_hunt/functional/matrix"
BLD="$REPO/_hunt/build-$LABEL"
LOG="$REPO/_hunt/functional/logs/$LABEL"
mkdir -p "$OUT" "$(dirname "$LOG")"
rm -rf "$BLD"
{
  cmake -S "$REPO" -B "$BLD" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER="$CC" -DCMAKE_CXX_COMPILER="$CXX" \
    -DCMAKE_CXX_FLAGS="$FLAGS" -DCXX14_ENABLE_INFRA_TESTS=ON "$@" > "$LOG.cfg.log" 2>&1 || { echo "RESULT $LABEL rc=2 cfg-FAIL"; exit 2; }
  # 只构建 functional 相关 target（含 oracle 参考侧 / selfsuff），大幅缩短矩阵时间
  targets=$(cd "$BLD" && cmake --build . --target help 2>/dev/null | sed -n 's/^\.\.\. \([^ ]*\).*/\1/p' | grep -i "${TARGET_PATTERN:-functional}" | tr '\n' ' ')
  (cd "$BLD" && cmake --build . -j"$(nproc)" --target $targets > "$LOG.build.log" 2>&1) || { echo "RESULT $LABEL rc=3 build-FAIL"; tail -5 "$LOG.build.log"; exit 3; }
  warns=$(grep -c 'warning:' "$LOG.build.log" || true)
  (cd "$BLD" && ctest -R "${TARGET_PATTERN:-functional}" -j"$(nproc)" --output-on-failure > "$LOG.ctest.log" 2>&1)
  rc=$?
  summary=$(grep -E 'tests passed|tests failed' "$LOG.ctest.log" | tail -1)
  echo "RESULT $LABEL rc=$rc warns=$warns $summary"
} 2>&1 | tee "$OUT/$LABEL.txt"
