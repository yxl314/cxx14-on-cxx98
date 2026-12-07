#!/bin/bash
# =============================================================================
# run_remote.sh <host> <label> <cc> <cxx> [arch]
# chrono 模块 bug 狩猎的跨平台执行器（只跑 chrono 用例 + 狩猎探针，不跑全量
# 335——全量由平台矩阵任务负责）。
#
#   host : ssh 别名（localhost/ubuntu22/ubuntu16/centos6/macos/win11）
#   arch : 64 | 32（默认 64；32 需要远端 multilib）
#
# 远端步骤：
#   1) rsync 工作树（排除 .git/build*/bin）到 ~/cxx14-chrono-hunt/<label>/
#   2) cmake configure（tests ON）+ 只构建 chrono 单元测试目标
#   3) ctest -R chrono（13 个 chrono TU + oracle 契约）
#   4) 编译/运行 hunt_clock（C++98）与 hunt_diff（C++11/14 可用时）、
#      hunt_ratio 编译期差分（-fsyntax-only）
# 结果写 _hunt/chrono/results/<label>.txt（本机）。
# =============================================================================
set -uo pipefail

HOST="${1:?host}"; LABEL="${2:?label}"; CC="${3:?cc}"; CXX="${4:?cxx}"; ARCH="${5:-64}"
WT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$WT/_hunt/chrono/results"
mkdir -p "$OUT"
REMOTE_DIR="cxx14-chrono-hunt/$LABEL"
SSH="ssh -F $HOME/.ssh/config -o BatchMode=yes -o ConnectTimeout=10 -o ServerAliveInterval=30"
RSYNC="rsync -a --delete -e \"ssh -F $HOME/.ssh/config -o BatchMode=yes\" \
  --exclude .git --exclude 'build*' --exclude '_hunt/chrono/bin' \
  --exclude '_hunt/chrono/results' --exclude '*.o' --exclude '*.a'"

ARCH_FLAG=""
[ "$ARCH" = "32" ] && ARCH_FLAG="-m32"

LOG="$OUT/$LABEL.txt"
: > "$LOG"
log() { echo "$@" | tee -a "$LOG"; }

log "=== $LABEL host=$HOST cc=$CC cxx=$CXX arch=$ARCH ($(date -Is)) ==="

$SSH "$HOST" "mkdir -p ~/$REMOTE_DIR" >/dev/null 2>&1
eval "$RSYNC \"$WT/\" \"$HOST:~/$REMOTE_DIR/\"" >/dev/null 2>&1
rc=$?
log "RSYNC_RC=$rc"
[ $rc -eq 0 ] || { log "FAIL rsync"; exit 1; }

# 远端脚本（POSIX sh/bash；zsh 也能跑）
read -r -d '' REMOTE_SCRIPT <<'EOS'
set -u
CC="$1"; CXX="$2"; ARCH_FLAG="$3"; LABEL="$4"
export LC_ALL=C
CXXFLAGS="-O2 $ARCH_FLAG -Wall -Wextra -pedantic"
echo "--- toolchain ---"
$CXX --version 2>&1 | head -1
cmake --version 2>&1 | head -1
echo "--- configure (tests ON) ---"
rm -rf build
CMAJOR=$(cmake --version | sed -n 's/^cmake version \([0-9]*\)\.\([0-9]*\).*/\1\2/p')
if [ "${CMAJOR:-0}" -ge 313 ]; then
  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER="$CC" -DCMAKE_CXX_COMPILER="$CXX" -DCMAKE_CXX_FLAGS="$CXXFLAGS" > cfg.log 2>&1
else
  rm -rf build && mkdir -p build
  (cd build && cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER="$CC" -DCMAKE_CXX_COMPILER="$CXX" -DCMAKE_CXX_FLAGS="$CXXFLAGS") > cfg.log 2>&1
fi
rc=$?; echo "CONFIG_RC=$rc"; [ $rc -eq 0 ] || { tail -20 cfg.log; exit 1; }
echo "--- build chrono targets only ---"
targets=$(cd build && make help 2>/dev/null | grep -oE 'cxx14_test_[A-Za-z0-9_]*chrono[A-Za-z0-9_]*' | sort -u | tr '\n' ' ')
echo "CHRONO_TARGETS=$(echo $targets | wc -w)"
# CMake < 3.15 的 `cmake --build --target` 只接受单个目标 → 直接用 make；
# 且 CMake 2.8 的 Makefile 在「多个 target 并行」时会重复构建 gtest 静态库
# 产生 "No rule to make target tests/libcxx14_gtest_main.a" 竞态 → 先串行
# 预构建两个 gtest 库，再并行构建 chrono 目标。
if [ "${CMAJOR:-0}" -ge 315 ]; then
  cmake --build build --target $targets -j2 > build.log 2>&1
else
  make -C build cxx14_gtest cxx14_gtest_main -j1 > build.log 2>&1 &&   make -C build $targets -j2 >> build.log 2>&1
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
  $CXX -std=$STD $CXXFLAGS -Werror -Iinclude -fsyntax-only _hunt/chrono/hunt_ratio.cpp 2>ratio.log
  echo "RATIO_COMPILE_RC=$?"; [ -s ratio.log ] && head -10 ratio.log
else
  echo "DIFF_SKIP=no-c++11"
fi
echo "--- DONE ---"
EOS

$SSH "$HOST" "cd ~/$REMOTE_DIR && bash -c $(printf '%q' "$REMOTE_SCRIPT") _ $CC $CXX \"$ARCH_FLAG\" $LABEL" 2>&1 | grep -vE "WARNING|post-quantum|store now|upgraded|hostfile_replace|update_known_hosts|Read-only file system" | tee -a "$LOG"
log "=== $LABEL end ($(date -Is)) ==="
