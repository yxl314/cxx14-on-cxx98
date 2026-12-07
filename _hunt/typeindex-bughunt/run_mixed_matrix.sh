#!/usr/bin/env bash
# 混合标准/优化档交叉链接矩阵：第 1/2 个 TU 分别用不同 (std,opt) 编同一源码，
# 符号槽固定 tu98_/tu14_（槽名仅区分两个 TU）；主 TU 标准在 c++98 与 c++20 交替。
set -uo pipefail
H=_hunt/typeindex-bughunt
INC="-I include -I $H"
VS=("c++98 -O0" "c++98 -O3" "c++11 -O2" "c++14 -O2" "c++14 -O3" "c++17 -O3" "c++20 -O3")
fail=0; n=0; idx=0
for a in "${VS[@]}"; do
  for b in "${VS[@]}"; do
    set -- $a; sa=$1; oa=$2; set -- $b; sb=$1; ob=$2
    idx=$((idx+1))
    if [ $((idx % 2)) -eq 0 ]; then MSTD=c++98; else MSTD=c++20; fi
    g++ -std=$sa $oa -g -Wno-long-long $INC -DTI_TU=tu98 -c "$H/tu_export.cpp" -o "$H/mixA.o" 2>"$H/logs/mixA.err" || { echo "BUILD_FAIL A $a"; head -2 "$H/logs/mixA.err"; fail=1; continue; }
    g++ -std=$sb $ob -g -Wno-long-long $INC -DTI_TU=tu14 -c "$H/tu_export.cpp" -o "$H/mixB.o" 2>"$H/logs/mixB.err" || { echo "BUILD_FAIL B $b"; head -2 "$H/logs/mixB.err"; fail=1; continue; }
    outp="$H/mixbin"
    g++ -std=$MSTD -O1 -g -Wno-long-long $INC "$H/hunt_cross_tu.cpp" "$H/mixA.o" "$H/mixB.o" -o "$outp" 2>"$H/logs/mixlink.err" || { echo "LINK_FAIL $a + $b (main $MSTD)"; head -3 "$H/logs/mixlink.err"; fail=1; continue; }
    res=$("$outp" 2>&1 | grep -a "SUMMARY")
    n=$((n+1))
    case "$res" in *"failures=0"*) : ;; *) echo "FAIL $a + $b (main $MSTD): $res"; fail=1 ;; esac
  done
done
echo "MIXED_MATRIX cases=$n fail=$fail"
exit $fail
