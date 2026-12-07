#!/usr/bin/env bash
# 远端旧编译器跑 smart_ptr 并发压力 harness（C++98 + pthread）
set -uo pipefail
export PATH=/home/wpx/桌面/tmp/_bitset-bin:$PATH
H="$1"; SNAPDIR="$2"; OUT="$3"; SCALE="${4:-8}"; shift 4
SRC=_hunt/smart_ptr-bughunt/stress_smart.cpp
SSH="ssh -o BatchMode=yes -o ConnectTimeout=10 $H"
$SSH "cat > /tmp/stress_smart.cpp" < "$SRC" || { echo "TRANSFER FAIL"; exit 1; }
{
  echo "===== $H ($SNAPDIR) scale=$SCALE ====="
  for cxx in "$@"; do
    for arch in 64 32; do
      if [ "$arch" = 32 ]; then M32="-m32"; else M32=""; fi
      echo "--- $cxx $arch-bit ---"
      $SSH "cd $SNAPDIR && $cxx $M32 -std=c++98 -O2 -Wno-long-long -pthread -I include /tmp/stress_smart.cpp -o /tmp/stress_sp 2>/tmp/stress_build.err; rc=\$?; if [ \$rc -eq 0 ]; then timeout 240 /tmp/stress_sp $SCALE 2>&1 | tail -3; else echo BUILD_FAIL; head -6 /tmp/stress_build.err; fi"
    done
  done
} > "$OUT" 2>&1
echo "DONE $H" >> "$OUT"
