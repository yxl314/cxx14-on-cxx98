#!/usr/bin/env bash
# p1 API 语义矩阵：编译器 × 后端 × 优化 × 架构
set -u
INC=../../../include
run() { # label extra...
  local label=$1; shift
  local out="p1_${label}.bin"
  if ! "$@" -I$INC p1_api.cpp -o "$out" > "p1_${label}.log" 2>&1; then
    echo "COMPILE-FAIL $label"; tail -3 "p1_${label}.log"; return 1
  fi
  local res; res=$(./"$out" 2>&1); local rc=$?
  local line; line=$(echo "$res" | tail -1)
  local back; back=$(echo "$res" | grep -o 'backend=[0-9]*')
  if [ $rc -eq 0 ]; then echo "PASS $label $back $line"; else echo "FAIL $label $back"; echo "$res" | grep FAIL | head -5; fi
}
for std in c++98; do
 for cc in "g++" "g++-11" "g++-5" "g++-4.4" "clang++"; do
  for opt in -O0 -O2 -O3; do
   run "${cc#g++}_${opt}_default" $cc -std=$std -pedantic -Wall -Wextra $opt
   run "${cc#g++}_${opt}_sync"    $cc -std=$std -pedantic -Wall -Wextra $opt -DCXX14_FORCE_SYNC_BACKEND
   run "${cc#g++}_${opt}_lock"    $cc -std=$std -pedantic -Wall -Wextra $opt -DCXX14_FORCE_LOCK_BACKEND
  done
 done
done
