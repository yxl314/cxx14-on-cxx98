#!/usr/bin/env bash
# 本机基线矩阵（lead 用）：gcc15/gcc11/clang22 × O1/O2/O3/Debug × 64/32
# 结果写 _matrix/results/，日志 _matrix/logs/
set -uo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$REPO/_matrix/results"; LOG="$REPO/_matrix/logs"
mkdir -p "$OUT" "$LOG"
cd "$REPO"

run() { # label cc cxx opt arch [额外 cmake 参数...]
  local label=$1 cc=$2 cxx=$3 opt=$4 arch=$5
  shift 5
  echo "=== $label ($cc $opt $arch $*) ==="
  bash _matrix/run_matrix.sh localhost "$label" "$cc" "$cxx" "$opt" "$arch" "$@" 2>&1 | tee "$LOG/$label.log" | tail -2
}

# 基线（先跑最有代表性的 8 个配置，避免一次性耗时过长）
run local-gcc15-o3-64   gcc    g++    O3   64
run local-gcc15-o3-32   gcc    g++    O3   32
run local-gcc15-o1-64   gcc    g++    O1   64
run local-gcc15-dbg-64  gcc    g++    Debug 64
run local-gcc11-o2-64   gcc-11 g++-11 O2   64
run local-clang22-o3-64 clang  clang++ O3  64
run local-clang22-o2-32 clang  clang++ O2  32
run local-gcc15-o2-64   gcc    g++    O2   64
# atomic 专项（task-17）：无 486 RMW 的 i386 降级锁池 + 三后端强制矩阵
run local-gcc15-o2-32-i386 gcc g++ O2 32 \
  "-DCMAKE_CXX_FLAGS=-O2 -m32 -march=i386 -Wall -Wextra -pedantic"
run local-gcc15-sync-64 gcc g++ O2 64 "-DCXX14_FORCE_SYNC_BACKEND=1"
run local-gcc15-lock-64 gcc g++ O2 64 "-DCXX14_FORCE_LOCK_BACKEND=1"
run local-gcc15-o2-32-sync gcc g++ O2 32 "-DCXX14_FORCE_SYNC_BACKEND=1"
echo "=== 基线矩阵完成 ==="
