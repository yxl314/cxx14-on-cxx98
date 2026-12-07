#!/usr/bin/env bash
# 远端旧编译器跑 memory harness（centos6 gcc4.4.7/clang3.4；ubuntu16 gcc5.4/clang3.8）
set -uo pipefail
export PATH=/home/wpx/桌面/tmp/_bitset-bin:$PATH
H="$1"; SNAPDIR="$2"; OUT="$3"; shift 3
SRC=_hunt/memory-bughunt/hunt_memory.cpp
SSH="ssh -o BatchMode=yes -o ConnectTimeout=10 $H"
$SSH "cat > /tmp/hunt_memory.cpp" < "$SRC" || { echo "TRANSFER FAIL"; exit 1; }
{
  echo "===== $H ($SNAPDIR) ====="
  for cxx in "$@"; do
    for arch in 64 32; do
      if [ "$arch" = 32 ]; then M32="-m32"; else M32=""; fi
      echo "--- $cxx $arch-bit ---"
      $SSH "cd $SNAPDIR && $cxx $M32 -std=c++98 -O2 -Wno-long-long -I include /tmp/hunt_memory.cpp -o /tmp/hunt_mem 2>/tmp/hunt_mem_build.err; rc=\$?; if [ \$rc -eq 0 ]; then /tmp/hunt_mem 2>&1 | tail -3; else echo BUILD_FAIL; head -6 /tmp/hunt_mem_build.err; fi"
    done
  done
} > "$OUT" 2>&1
echo "DONE $H" >> "$OUT"
