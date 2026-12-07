#!/usr/bin/env bash
# 远端（旧编译器）跑 bitset 模型差分 harness：gcc4.4.7/clang3.4 (centos6)、gcc5.4/clang3.8 (ubuntu16)
set -uo pipefail
export PATH=/home/wpx/桌面/tmp/_bitset-bin:$PATH
H="$1"; SNAPDIR="$2"; OUT="$3"; shift 3
SRC=_hunt/bitset-bughunt/hunt_bitset.cpp
EDGE=_hunt/bitset-bughunt/edge_bitset.cpp
SSH="ssh -o BatchMode=yes -o ConnectTimeout=10 $H"
$SSH "cat > /tmp/hunt_bitset.cpp" < "$SRC" || { echo "TRANSFER FAIL"; exit 1; }
$SSH "cat > /tmp/edge_bitset.cpp" < "$EDGE" || { echo "TRANSFER FAIL"; exit 1; }
{
  echo "===== $H ($SNAPDIR) ====="
  for cxx in "$@"; do
    echo "--- $cxx 64-bit ---"
    $SSH "cd $SNAPDIR && $cxx -std=c++98 -O2 -Wno-long-long -I include /tmp/hunt_bitset.cpp -o /tmp/hunt98 2>/tmp/hunt_build.err; rc=\$?; if [ \$rc -eq 0 ]; then /tmp/hunt98 1 80 2>&1 | tail -1; /tmp/hunt98 2 80 2>&1 | tail -1; else echo BUILD_FAIL; head -5 /tmp/hunt_build.err; fi"
    echo "--- $cxx 64-bit edge ---"
    $SSH "cd $SNAPDIR && $cxx -std=c++98 -O2 -Wall -Wextra -pedantic -Werror -I include /tmp/edge_bitset.cpp -o /tmp/edge98 2>/tmp/edge_build.err; rc=\$?; if [ \$rc -eq 0 ]; then /tmp/edge98 2>&1 | tail -2; else echo BUILD_FAIL; head -5 /tmp/edge_build.err; fi"
    echo "--- $cxx 32-bit (-m32) ---"
    $SSH "cd $SNAPDIR && $cxx -m32 -std=c++98 -O2 -Wno-long-long -I include /tmp/hunt_bitset.cpp -o /tmp/hunt98_32 2>/tmp/hunt32_build.err; rc=\$?; if [ \$rc -eq 0 ]; then /tmp/hunt98_32 1 80 2>&1 | tail -1; else echo BUILD_FAIL; head -5 /tmp/hunt32_build.err; fi"
    echo "--- $cxx 32-bit edge ---"
    $SSH "cd $SNAPDIR && $cxx -m32 -std=c++98 -O2 -Wall -Wextra -pedantic -Werror -I include /tmp/edge_bitset.cpp -o /tmp/edge98_32 2>/tmp/edge32_build.err; rc=\$?; if [ \$rc -eq 0 ]; then /tmp/edge98_32 2>&1 | tail -2; else echo BUILD_FAIL; head -5 /tmp/edge32_build.err; fi"
  done
} > "$OUT" 2>&1
echo "DONE $H" >> "$OUT"
