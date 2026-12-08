#!/usr/bin/env bash
# =============================================================================
# local-matrix.sh —— 本机多配置矩阵（v8.3 最终验收，本机口径）
#
# 覆盖：gcc15/gcc11/clang22 × Debug/O2/O3 × 64/32 位；另跑一轮 ASan+UBSan。
# 每配置记录：configure rc / build rc / warning 数 / ctest 结果 →
#   _matrix/results/local-<label>.txt，完整日志 _matrix/logs/local-<label>.*.log
#
# 用法：_matrix/local-matrix.sh [label-filter]
# =============================================================================
set -uo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO" || exit 1
OUT="$REPO/_matrix/results"; LOG="$REPO/_matrix/logs"
mkdir -p "$OUT" "$LOG"
FILTER="${1:-}"
JOBS="${CXX14_JOBS:-6}"

run_cfg() {
  local label="$1" cc="$2" cxx="$3" build_type="$4" flags="$5"
  [ -n "$FILTER" ] && [[ "$label" != *"$FILTER"* ]] && return 0
  local bdir="$REPO/_lm/$label"
  local cfg="$LOG/local-$label.cfg.log" build="$LOG/local-$label.build.log"
  local ct="$LOG/local-$label.ctest.log"
  rm -rf "$bdir"
  echo "===== $label (cc=$cc cxx=$cxx type=$build_type flags='$flags')"
  cmake -S . -B "$bdir" -DCMAKE_BUILD_TYPE="$build_type" \
        -DCMAKE_C_COMPILER="$cc" -DCMAKE_CXX_COMPILER="$cxx" \
        -DCMAKE_CXX_FLAGS="$flags" -DCXX14_ENABLE_INFRA_TESTS=ON > "$cfg" 2>&1
  local cfg_rc=$?
  cmake --build "$bdir" -j "$JOBS" > "$build" 2>&1
  local build_rc=$?
  local warns; warns=$(grep -c 'warning:' "$build" 2>/dev/null || true)
  ctest --test-dir "$bdir" -j "$JOBS" > "$ct" 2>&1
  local ct_rc=$?
  local summary; summary=$(grep -E 'tests passed|tests failed' "$ct" | tail -1)
  local failed; failed=$(grep -cE '^\s*[0-9]+ - ' "$ct" 2>/dev/null || true)
  local line="RESULT local-$label cfg=$cfg_rc build=$build_rc warns=$warns failed=$failed ct=$ct_rc $summary"
  echo "$line" | tee "$OUT/local-$label.txt"
  if [ "$failed" != "0" ]; then
    grep -E '^\s*[0-9]+ - ' "$ct" | head -8 | sed 's/^/  /'
  fi
  if [ "$warns" != "0" ]; then
    grep 'warning:' "$build" | head -5 | sed 's/^/  W /'
  fi
}

# ---- gcc 15 ----
run_cfg gcc15-debug-64  gcc g++ Debug   ""
run_cfg gcc15-o2-64     gcc g++ Release ""
run_cfg gcc15-o3-64     gcc g++ Release "-O3"
run_cfg gcc15-o2-32     gcc g++ Release "-m32"
run_cfg gcc15-o3-32     gcc g++ Release "-O3 -m32"
# ---- gcc 11 ----
run_cfg gcc11-o2-64     gcc-11 g++-11 Release ""
run_cfg gcc11-o2-32     gcc-11 g++-11 Release "-m32"
# ---- clang 22 ----
run_cfg clang22-debug-64 clang clang++ Debug   ""
run_cfg clang22-o2-64    clang clang++ Release ""
run_cfg clang22-o3-64    clang clang++ Release "-O3"
run_cfg clang22-o2-32    clang clang++ Release "-m32"
# ---- ASan + UBSan（-static-libasan 避免 “ASan runtime does not come first”）----
run_cfg gcc15-asan-ubsan gcc g++ Debug \
  "-fsanitize=address,undefined -static-libasan -fno-omit-frame-pointer -fno-sanitize-recover=undefined"
# ---- TSan（并发数据竞争口径；动态 libtsan：静态库与测试自带的全局
#      operator new/delete 替换冲突（edge_cases_test 会 multiple definition）----
run_cfg gcc15-tsan gcc g++ Debug \
  "-fsanitize=thread -fno-omit-frame-pointer"

echo
echo "===== 汇总（本机矩阵）====="
cat "$OUT"/local-*.txt 2>/dev/null
