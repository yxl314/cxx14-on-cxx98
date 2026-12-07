#!/usr/bin/env bash
# 远端旧编译器：core + 跨 TU + 混合标准 + -fno-rtti + 32 位
set -uo pipefail
export PATH=/home/wpx/桌面/tmp/_bitset-bin:$PATH
HOST="$1"; SNAP="$2"; OUT="$3"; shift 3
SSH="ssh -o BatchMode=yes -o ConnectTimeout=10 $HOST"
$SSH "rm -rf /tmp/tihunt && mkdir -p /tmp/tihunt" || { echo "SSH_FAIL"; exit 1; }
for f in hunt_typeindex.cpp tu_shared_types.hpp tu_export.cpp hunt_cross_tu.cpp fno_rtti_main.cpp rtti_tu.cpp; do
  $SSH "cat > /tmp/tihunt/$f" < "_hunt/typeindex-bughunt/$f" || { echo "TRANSFER_FAIL $f"; exit 1; }
done
{
  echo "===== $HOST ($SNAP) ====="
  for cxx in "$@"; do
    echo "### $cxx"
    $SSH "cd $SNAP && SNAP_DIR=\$PWD && cd /tmp/tihunt 
      $cxx -std=c++98 -O2 -Wno-long-long -I \$SNAP_DIR/include -I /tmp/tihunt hunt_typeindex.cpp -o hunt98 2>/tmp/ti_b1.err && ./hunt98 | tail -2 || { echo CORE98_FAIL; head -4 /tmp/ti_b1.err; }
      $cxx -std=c++98 -O2 -Wno-long-long -I \$SNAP_DIR/include -I /tmp/tihunt -DTI_TU=tu98 -c tu_export.cpp -o tu98.o 2>/tmp/ti_b2.err && $cxx -std=c++98 -O2 -Wno-long-long -I \$SNAP_DIR/include -I /tmp/tihunt -DTI_TU=tu14 -c tu_export.cpp -o tu14s.o 2>/tmp/ti_b2b.err && $cxx -std=c++98 -O2 -Wno-long-long -I \$SNAP_DIR/include -I /tmp/tihunt hunt_cross_tu.cpp tu98.o tu14s.o -o cross98 2>/tmp/ti_b3.err && ./cross98 | tail -2 || { echo CROSS98_FAIL; head -3 /tmp/ti_b2.err /tmp/ti_b2b.err /tmp/ti_b3.err; }
      $cxx -std=c++98 -O2 -fno-rtti -Wno-long-long -I \$SNAP_DIR/include -I /tmp/tihunt -c fno_rtti_main.cpp -o nortti.o 2>/tmp/ti_b4.err && $cxx -std=c++98 -O2 -Wno-long-long -I \$SNAP_DIR/include -I /tmp/tihunt -c rtti_tu.cpp -o rttitu.o 2>/tmp/ti_b5.err && $cxx nortti.o rttitu.o -o nortti 2>/tmp/ti_b6.err && ./nortti | tail -2 || { echo NORtti_FAIL; head -3 /tmp/ti_b4.err /tmp/ti_b5.err; }
      if $cxx -std=c++14 -x c++ -c -o /tmp/t14.o - <<<'int main(){return 0;}' 2>/dev/null; then
        $cxx -std=c++14 -O3 -Wno-long-long -I \$SNAP_DIR/include -I /tmp/tihunt -DTI_TU=tu14 -c tu_export.cpp -o tu14.o 2>/tmp/ti_b7.err && $cxx -std=c++98 -O2 -Wno-long-long -I \$SNAP_DIR/include -I /tmp/tihunt hunt_cross_tu.cpp tu98.o tu14.o -o crossmix 2>/tmp/ti_b8.err && ./crossmix | tail -2 || { echo CROSSMIX_FAIL; head -3 /tmp/ti_b7.err /tmp/ti_b8.err; }
        $cxx -std=c++14 -O2 -Wno-long-long -I \$SNAP_DIR/include -I /tmp/tihunt hunt_typeindex.cpp -o hunt14 2>/tmp/ti_b9.err && ./hunt14 | tail -1 || { echo CORE14_FAIL; head -3 /tmp/ti_b9.err; }
      else echo 'HAS_CXX14=0'; fi
      if $cxx -m32 -std=c++98 -O2 -Wno-long-long -I \$SNAP_DIR/include -I /tmp/tihunt hunt_typeindex.cpp -o hunt32 2>/tmp/ti_b10.err; then
        ./hunt32 | tail -2
        $cxx -m32 -std=c++98 -O2 -Wno-long-long -I \$SNAP_DIR/include -I /tmp/tihunt -DTI_TU=tu98 -c tu_export.cpp -o tu32.o 2>/tmp/ti_b11.err && $cxx -m32 -std=c++98 -O2 -Wno-long-long -I \$SNAP_DIR/include -I /tmp/tihunt -DTI_TU=tu14 -c tu_export.cpp -o tu14b32.o 2>/tmp/ti_b11b.err && $cxx -m32 -std=c++98 -O2 -Wno-long-long -I \$SNAP_DIR/include -I /tmp/tihunt hunt_cross_tu.cpp tu32.o tu14b32.o -o cross32 2>/tmp/ti_b12.err && ./cross32 | tail -2 || { echo CROSS32_FAIL; head -3 /tmp/ti_b11.err /tmp/ti_b11b.err /tmp/ti_b12.err; }
      else echo 'HAS_M32=0'; head -2 /tmp/ti_b10.err; fi"
  done
} > "$OUT" 2>&1
echo "DONE $HOST" >> "$OUT"
