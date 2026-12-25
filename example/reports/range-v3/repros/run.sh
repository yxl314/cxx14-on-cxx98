#!/bin/bash
here=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$here/../../../.." && pwd)
INC="$REPO/include"
CXX=${CXX:-g++}
pass=0; fail=0
compile_run() {
  $CXX -std=c++14 -isystem "$INC" "$here/$1" -o "$here/.bin" 2>/dev/null && "$here/.bin" >/dev/null 2>&1
  echo $?
}
run_fixed() {
  local rc; rc=$(compile_run "$1")
  if [ "$rc" -eq 1 ]; then
    echo "PASS(FIXED-NOT-REPRODUCED) $(basename "$1")"; pass=$((pass+1))
  else
    echo "FAIL(expected fixed, rc=$rc) $(basename "$1")"; fail=$((fail+1))
  fi
}
run_repro() {
  local rc; rc=$(compile_run "$1")
  if [ "$rc" -eq 0 ]; then
    echo "PASS(REPRODUCED) $(basename "$1")"; pass=$((pass+1))
  else
    echo "FAIL(expected reproduced, rc=$rc) $(basename "$1")"; fail=$((fail+1))
  fi
}
run_compiles() {
  local rc; rc=$(compile_run "$1")
  if [ "$rc" -eq 0 ]; then
    echo "PASS(FIXED-COMPILES) $(basename "$1")"; pass=$((pass+1))
  else
    echo "FAIL(expected compile+run, rc=$rc) $(basename "$1")"; fail=$((fail+1))
  fi
}
run_cerr() {
  if $CXX -std=c++14 -isystem "$INC" -fsyntax-only "$here/$1" >/dev/null 2>&1; then
    echo "FAIL(compiled unexpectedly) $(basename "$1")"; fail=$((fail+1))
  else
    echo "PASS(REPRODUCED-COMPILE-ERROR) $(basename "$1")"; pass=$((pass+1))
  fi
}
run_positive() {
  local rc; rc=$(compile_run "$1")
  if [ "$rc" -eq 0 ]; then
    echo "PASS(POSITIVE) $(basename "$1")"; pass=$((pass+1))
  else
    echo "FAIL(positive) $(basename "$1")"; fail=$((fail+1))
  fi
}

run_fixed r01_A1_is_nothrow_destructible.cpp
run_fixed r02_A2_rvalue_ref_traits.cpp
run_fixed r03_A4_move_only_traits.cpp
run_compiles r04_B1_integral_constant_constexpr.cpp
run_positive r04b_B1_value_ok.cpp
run_repro r05_B2_std_tag_boundary.cpp
run_cerr r06_B3_move_tag_vs_rvalue.cpp
run_positive r07_positive_vector_sort.cpp
run_positive r08_positive_unique_ptr_move.cpp
run_positive r09_b6_b9_public_api.cpp
echo "--- pass=$pass fail=$fail"
[ "$fail" -eq 0 ]
