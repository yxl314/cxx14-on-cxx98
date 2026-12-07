#!/bin/bash
# 远端执行体（M-memory 修复矩阵）：configure → 构建 memory/smart_ptr 相关测试目标 → ctest。
set -u
CC="${1:-}"; CXX="${2:-}"; LABEL="${3:-}"; shift 3 2>/dev/null || true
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
targets=$(make -C build help 2>/dev/null | sed -n 's/^\.\.\. //p' | grep 'cxx14_test_' \
  | grep -E 'memory|smart_ptr' | tr '\n' ' ')
[ -z "$targets" ] && { echo "notargets"; exit 1; }
if [ "$OLD" = "1" ]; then
  make -C build -j2 $targets > build.log 2>&1 || { echo "buildfail"; tail -25 build.log; exit 1; }
else
  cmake --build build -j2 --target $targets > build.log 2>&1 || { echo "buildfail"; tail -25 build.log; exit 1; }
fi
WARNS=$(grep -c 'warning:' build.log || true)
( cd build && ctest -R 'memory|smart_ptr' --output-on-failure --timeout 300 -j2 > ctest.log 2>&1 ); rc=$?
SUMMARY=$(grep -E 'tests passed|tests failed' build/ctest.log | tail -1)
FAILS=$(grep -cE '\*\*\*Failed|Not Run' build/ctest.log || true)
echo "RESULT $LABEL rc=$rc warns=$WARNS fails=$FAILS $SUMMARY"
