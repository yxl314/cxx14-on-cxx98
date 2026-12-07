#!/bin/bash
# 远端执行体：configure → 只构建 concurrency 相关测试目标 → ctest（含超时/挂起检测）。
# 用法：remote-build.sh <cc> <cxx> <label> [extra cmake args...]
set -u
CC="${1:-}"; CXX="${2:-}"; LABEL="${3:-}"; shift 3 2>/dev/null || true
EXTRA="$*"
FLAGS='-O2 -Wall -Wextra -pedantic'
set -- -DCMAKE_BUILD_TYPE=Release
[ -n "$CC" ] && set -- "$@" -DCMAKE_C_COMPILER="$CC"
[ -n "$CXX" ] && set -- "$@" -DCMAKE_CXX_COMPILER="$CXX"
set -- "$@" "-DCMAKE_CXX_FLAGS=$FLAGS"
CVER=$(cmake --version | head -1 | sed -n 's/cmake version \([0-9.]*\).*/\1/p')
OLD=0
if [ -n "$CVER" ] && [ "$(printf '%s\n3.13\n' "$CVER" | sort -V | head -1)" != "3.13" ]; then OLD=1; fi
echo "cmake=$CVER old_style=$OLD"
rm -rf build
if [ "$OLD" = "1" ]; then
  mkdir build && ( cd build && cmake .. "$@" ) > cfg.log 2>&1 || { echo "cfgfail"; tail -15 cfg.log; exit 1; }
else
  cmake -S . -B build "$@" > cfg.log 2>&1 || { echo "cfgfail"; tail -15 cfg.log; exit 1; }
fi
targets=$(make -C build help 2>/dev/null | sed -n 's/^\.\.\. //p' | grep 'cxx14_test_' | grep concurrency | tr '\n' ' ')
[ -z "$targets" ] && { echo "notargets"; exit 1; }
# 无 C++14 参考侧的编译器（gcc4.4.7/clang3.4）：3 个 oracle 测试 TU 引用
# cxx14_oracle_* 符号，CMake 跳过探测未覆盖该命名 → 链接失败。为了得到
# 其余 27 项矩阵证据，这里显式剔除并记录（缺陷已作为 finding 上报）。
if grep -q "SKIP oracle 用例" cfg.log; then
  targets=$(printf '%s\n' $targets | grep -vE 'cxx14_test_unit_concurrency_(concurrency_enums|concurrency_lock|concurrency_thread_id)_test$' | tr '\n' ' ')
  echo "oracle-unsupported: excluded 3 concurrency oracle test TUs"
fi
if [ "$OLD" = "1" ]; then
  make -C build -j2 $targets > build.log 2>&1 || { echo "buildfail"; tail -25 build.log; exit 1; }
else
  cmake --build build -j2 --target $targets > build.log 2>&1 || { echo "buildfail"; tail -25 build.log; exit 1; }
fi
WARNS=$(grep -c 'warning:' build.log || true)
( cd build && ctest -R 'concurrency' --output-on-failure --timeout 300 -j2 > ctest.log 2>&1 ); rc=$?
SUMMARY=$(grep -E 'tests passed|tests failed' build/ctest.log | tail -1)
FAILS=$(grep -cE '\*\*\*Failed|Not Run' build/ctest.log || true)
echo "RESULT $LABEL rc=$rc warns=$WARNS fails=$FAILS $SUMMARY"
