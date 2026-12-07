#!/usr/bin/env bash
# =============================================================================
# run_sanitizers.sh —— smart_ptr 的 TSan/ASan 可复现入口（task-37 P3-5）
#
# 背景：契约 docs/test-contract/smart_ptr.md 勾选了「TSan 0 data race」，但仓库
# 原先没有可复现的 TSan 目标/脚本。本脚本复用 task-36 狩猎 harness
# （stress_smart.cpp：引用计数并发拷贝 ≥1e6 RMW、weak_ptr::lock 与最后
# shared_ptr 释放竞态、enable_shared_from_this、原子自由函数锁池、工厂并发），
# 一条命令即可复核「TSan/ASan 0 报告」。
#
# 用法：
#   _hunt/smart_ptr-tsan/run_sanitizers.sh            # TSan(scale=1,3)+ASan
#   CXX=clang++-22 _hunt/smart_ptr-tsan/run_sanitizers.sh
#   _hunt/smart_ptr-tsan/run_sanitizers.sh --tsan     # 只跑 TSan
#   _hunt/smart_ptr-tsan/run_sanitizers.sh --asan     # 只跑 ASan/LSan/UBSan
#
# 退出码：0 = 全部 0 报告且 0 失败；非 0 = 有病报告/失败（输出 SUMMARY 供审计）。
# 注意：ASan 与 TSan 不能同时链接，所以分两次编译；build/ 已 gitignore。
# =============================================================================
set -uo pipefail

DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$DIR/../.." && pwd)"
CXX="${CXX:-g++}"
BUILD="$DIR/build"
LOG="$BUILD/logs"
mkdir -p "$LOG"

MODE="all"
case "${1:-}" in
  --tsan) MODE="tsan" ;;
  --asan) MODE="asan" ;;
  ""|--all) MODE="all" ;;
  *) echo "用法: $0 [--tsan|--asan]" >&2; exit 2 ;;
esac

RC=0
SRC="$DIR/stress_smart.cpp"
INC="-I $REPO/include"

run_tsan() {
  local bin="$BUILD/stress_smart_tsan"
  echo "== TSan 构建（$CXX -fsanitize=thread） =="
  "$CXX" -std=c++98 -O1 -g -fsanitize=thread -fno-omit-frame-pointer \
         -pthread $INC "$SRC" -o "$bin" || { echo "TSan 编译失败"; RC=1; return; }
  local total_race=0
  local s
  for s in 1 3; do
    local log="$LOG/tsan_scale${s}.log"
    TSAN_OPTIONS="halt_on_error=0 exitcode=0 second_deadlock_stack=1" \
      "$bin" "$s" >"$log" 2>&1
    local fail=$?
    local race
    race=$(grep -c "WARNING: ThreadSanitizer" "$log" 2>/dev/null || true)
    local errors
    errors=$(grep -c "SUMMARY: ThreadSanitizer" "$log" 2>/dev/null || true)
    total_race=$((total_race + errors))
    echo "TSan scale=$s: failures=$fail data_race_reports=$errors（WARNING 行 $race）"
    [ "$fail" -eq 0 ] || RC=1
    [ "$errors" -eq 0 ] || RC=1
  done
  echo "SUMMARY tsan data_race_reports=$total_race"
}

run_asan() {
  local bin="$BUILD/stress_smart_asan"
  echo "== ASan/LSan/UBSan 构建（$CXX -fsanitize=address,undefined） =="
  "$CXX" -std=c++98 -O1 -g -fsanitize=address,undefined \
         -fno-omit-frame-pointer $INC "$SRC" -o "$bin" \
    || { echo "ASan 编译失败"; RC=1; return; }
  local log="$LOG/asan_scale1.log"
  ASAN_OPTIONS="detect_leaks=1 verify_asan_link_order=0" \
    UBSAN_OPTIONS="halt_on_error=0 print_stacktrace=1" \
    "$bin" 1 >"$log" 2>&1
  local fail=$?
  local errs
  errs=$(grep -cE "ERROR: AddressSanitizer|ERROR: LeakSanitizer|runtime error:" "$log" 2>/dev/null || true)
  echo "ASan/LSan/UBSan: failures=$fail sanitizer_errors=$errs"
  [ "$fail" -eq 0 ] || RC=1
  [ "$errs" -eq 0 ] || RC=1
  echo "SUMMARY asan sanitizer_errors=$errs"
}

[ "$MODE" = "all" ] || [ "$MODE" = "tsan" ] && run_tsan
[ "$MODE" = "all" ] || [ "$MODE" = "asan" ] && run_asan

echo "== 结论：$([ "$RC" -eq 0 ] && echo PASS（0 报告 / 0 失败） || echo FAIL（见上） ) =="
exit "$RC"
