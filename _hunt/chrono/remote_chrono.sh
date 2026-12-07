#!/bin/bash
# =============================================================================
# remote_chrono.sh <cc> <cxx> <arch-flag> <label>
# 远端执行体（由 run_remote.sh rsync 后调用；避免长命令 ssh 引号问题）。
# 前置：工作树已同步到当前目录，且至少 configure 过一次（build/ 存在）。
# =============================================================================
set -u
CC="${1:-gcc}"; CXX="${2:-g++}"; ARCH_FLAG="${3:-}"; LABEL="${4:-local}"
export LC_ALL=C

CXXFLAGS="-O2 $ARCH_FLAG -Wall -Wextra -pedantic"
echo "--- toolchain ---"
$CXX --version 2>&1 | head -1
cmake --version 2>&1 | head -1

echo "--- configure (tests ON) ---"
rm -rf build
CMAJOR=$(cmake --version | sed -n 's/^cmake version \([0-9]*\)\.\([0-9]*\).*/\1\2/p')
if [ "${CMAJOR:-0}" -ge 313 ]; then
  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER="$CC" -DCMAKE_CXX_COMPILER="$CXX" \
    -DCMAKE_CXX_FLAGS="$CXXFLAGS" > cfg.log 2>&1
else
  rm -rf build && mkdir -p build
  (cd build && cmake .. -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER="$CC" -DCMAKE_CXX_COMPILER="$CXX" \
    -DCMAKE_CXX_FLAGS="$CXXFLAGS") > cfg.log 2>&1
fi
rc=$?; echo "CONFIG_RC=$rc"; [ $rc -eq 0 ] || { tail -20 cfg.log; exit 1; }

echo "--- build chrono targets only ---"
targets=$(cd build && make help 2>/dev/null | grep -oE 'cxx14_test_[A-Za-z0-9_]*chrono[A-Za-z0-9_]*' | sort -u | tr '\n' ' ')
echo "CHRONO_TARGETS=$(echo $targets | wc -w)"
# CMake < 3.15 的 --target 只接受单目标；且 CMake 2.8 多目标并行会重复构建
# gtest 静态库（No rule to make target libcxx14_gtest_main.a）→ 先串行预构建。
if [ "${CMAJOR:-0}" -ge 315 ]; then
  cmake --build build --target $targets -j2 > build.log 2>&1
else
  make -C build cxx14_gtest cxx14_gtest_main -j1 > build.log 2>&1 && \
  make -C build $targets -j2 >> build.log 2>&1
fi
rc=$?; echo "BUILD_RC=$rc"; [ $rc -eq 0 ] || { grep -E "error|Error" build.log | head -15; exit 1; }
echo "BUILD_WARNINGS=$(grep -c 'warning:' build.log || true)"

echo "--- ctest -R chrono ---"
ctest --test-dir build -R chrono -j2 > ctest.log 2>&1
rc=$?; echo "CTEST_RC=$rc"
grep -E "tests passed|tests failed|Failed" ctest.log | tail -3

echo "--- hunt_clock (C++98) ---"
$CXX -std=c++98 $CXXFLAGS -Werror -Iinclude _hunt/chrono/hunt_clock.cpp -o hunt_clock 2>clock.log
rc=$?; echo "CLOCK_BUILD_RC=$rc"; [ $rc -eq 0 ] || head -10 clock.log
if [ $rc -eq 0 ]; then ./hunt_clock > clock.out 2>&1; echo "CLOCK_RUN_RC=$?"; tail -2 clock.out; fi

echo "--- hunt_diff (C++14 / C++11 探测) ---"
STD=""
for s in c++14 c++11 c++0x; do
  if echo 'int main(){}' | $CXX -std=$s -x c++ -fsyntax-only - >/dev/null 2>&1 \
     && echo '#include <chrono>
int main(){}' | $CXX -std=$s -x c++ -fsyntax-only - >/dev/null 2>&1; then
    STD=$s; break
  fi
done
echo "DIFF_STD=${STD:-none}"
if [ -n "$STD" ]; then
  $CXX -std=$STD $CXXFLAGS -Werror -Iinclude _hunt/chrono/hunt_diff.cpp -o hunt_diff 2>diff.log
  rc=$?; echo "DIFF_BUILD_RC=$rc"; [ $rc -eq 0 ] || head -10 diff.log
  if [ $rc -eq 0 ]; then ./hunt_diff > diff.out 2>&1; echo "DIFF_RUN_RC=$?"; tail -1 diff.out; fi
  $CXX -std=$STD $CXXFLAGS -Werror -Iinclude _hunt/chrono/hunt_extra.cpp -o hunt_extra 2>extra.log
  rc=$?; echo "EXTRA_BUILD_RC=$rc"; [ $rc -eq 0 ] || head -10 extra.log
  if [ $rc -eq 0 ]; then ./hunt_extra > extra.out 2>&1; echo "EXTRA_RUN_RC=$?"; tail -1 extra.out; fi
  $CXX -std=$STD $CXXFLAGS -Werror -Iinclude -fsyntax-only _hunt/chrono/hunt_ratio.cpp 2>ratio.log
  echo "RATIO_COMPILE_RC=$?"; [ -s ratio.log ] && head -10 ratio.log
else
  echo "DIFF_SKIP=no-c++11"
fi
echo "--- DONE ---"
