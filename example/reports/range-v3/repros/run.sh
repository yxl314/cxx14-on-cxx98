#!/bin/bash
# 最小复现：g++ -std=c++14 -isystem <repo>/include；逐条串行（单核约束）
here=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$here/../../../.." && pwd)
INC="$REPO/include"
CXX=${CXX:-g++}
pass=0; fail=0
run_ok() { # 该 TU 应编译并运行成功
  if $CXX -std=c++14 -isystem "$INC" "$here/$1" -o "$here/.bin" 2>/dev/null && "$here/.bin" >/dev/null 2>&1; then
    echo "PASS(REPRODUCED) $(basename "$1")"; pass=$((pass+1))
  else
    echo "FAIL $(basename "$1")"; fail=$((fail+1))
  fi
}
run_cerr() { # 该 TU 应编译失败
  if $CXX -std=c++14 -isystem "$INC" -fsyntax-only "$1" >/dev/null 2>&1; then
    echo "FAIL(compiled unexpectedly) $(basename "$1")"; fail=$((fail+1))
  else
    echo "PASS(REPRODUCED-COMPILE-ERROR) $(basename "$1")"; pass=$((pass+1))
  fi
}
run_ok r01_A1_is_nothrow_destructible.cpp
run_ok r02_A2_rvalue_ref_traits.cpp
run_ok r03_A4_move_only_traits.cpp
run_cerr r04_B1_integral_constant_constexpr.cpp
run_ok r04b_B1_value_ok.cpp
run_ok r05_B2_std_tag_boundary.cpp
run_cerr r06_B3_move_tag_vs_rvalue.cpp
echo "--- pass=$pass fail=$fail"
[ "$fail" -eq 0 ]
