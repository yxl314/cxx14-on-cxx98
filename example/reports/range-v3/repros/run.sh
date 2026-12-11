#!/bin/bash
# 最小复现 / 修复验证 / 正向探针：-std=c++14 -isystem <repo>/include；逐条串行（单核约束）
#
# 口径（基线 main 9b062289，R4 类型萃取内建化之后）：
#   * r01/r02/r03：原 A1/A3/A4 缺陷 —— **已修复**（C++14 标准模式与 std 逐值一致），
#     修复验证程序以 1 退出（NOT-REPRODUCED）；
#   * r04：原 B5（integral_constant 非 constexpr）—— **已修复**，现可编译并运行；
#   * r05：B2（std::tuple_size 派生自 std tag）—— **仍开放**（复现，程序以 0 退出）；
#   * r06：B3（cxx14 tag 不能绑定 C++11 T&&）—— **仍开放**（编译失败）；
#   * r07/r08/r09：正向探针（替换 + compat 绕行 / 新公开 API 可用）。
# 说明：本脚本的「PASS」表示**当前基线下的预期结果成立**（修复项 = 不再复现，
# 开放项 = 复现），不是「缺陷存在」。
here=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$here/../../../.." && pwd)
INC="$REPO/include"
CXX=${CXX:-g++}
pass=0; fail=0
compile_run() { # 编译并运行；回显退出码
  $CXX -std=c++14 -isystem "$INC" "$here/$1" -o "$here/.bin" 2>/dev/null && "$here/.bin" >/dev/null 2>&1
  echo $?
}
run_fixed() { # 修复项：程序应编译并跑通（程序断言「不再复现」，以 1 退出）
  local rc; rc=$(compile_run "$1")
  if [ "$rc" -eq 1 ]; then
    echo "PASS(FIXED-NOT-REPRODUCED) $(basename "$1")"; pass=$((pass+1))
  else
    echo "FAIL(expected fixed, rc=$rc) $(basename "$1")"; fail=$((fail+1))
  fi
}
run_repro() { # 仍开放项：程序应演示差异（以 0 退出）
  local rc; rc=$(compile_run "$1")
  if [ "$rc" -eq 0 ]; then
    echo "PASS(REPRODUCED) $(basename "$1")"; pass=$((pass+1))
  else
    echo "FAIL(expected reproduced, rc=$rc) $(basename "$1")"; fail=$((fail+1))
  fi
}
run_compiles() { # 修复项（编译通过 + 运行 rc=0）
  local rc; rc=$(compile_run "$1")
  if [ "$rc" -eq 0 ]; then
    echo "PASS(FIXED-COMPILES) $(basename "$1")"; pass=$((pass+1))
  else
    echo "FAIL(expected compile+run, rc=$rc) $(basename "$1")"; fail=$((fail+1))
  fi
}
run_cerr() { # 仍开放项：该 TU 应编译失败
  if $CXX -std=c++14 -isystem "$INC" -fsyntax-only "$here/$1" >/dev/null 2>&1; then
    echo "FAIL(compiled unexpectedly) $(basename "$1")"; fail=$((fail+1))
  else
    echo "PASS(REPRODUCED-COMPILE-ERROR) $(basename "$1")"; pass=$((pass+1))
  fi
}
run_positive() { # 正向探针：应编译并运行成功
  local rc; rc=$(compile_run "$1")
  if [ "$rc" -eq 0 ]; then
    echo "PASS(POSITIVE) $(basename "$1")"; pass=$((pass+1))
  else
    echo "FAIL(positive) $(basename "$1")"; fail=$((fail+1))
  fi
}

# 已修复（A1/A3/A4/B5）
run_fixed r01_A1_is_nothrow_destructible.cpp
run_fixed r02_A2_rvalue_ref_traits.cpp
run_fixed r03_A4_move_only_traits.cpp
run_compiles r04_B1_integral_constant_constexpr.cpp
run_positive r04b_B1_value_ok.cpp
# 仍开放（B2/B3）
run_repro r05_B2_std_tag_boundary.cpp
run_cerr r06_B3_move_tag_vs_rvalue.cpp
# 正向探针
run_positive r07_positive_vector_sort.cpp
run_positive r08_positive_unique_ptr_move.cpp
run_positive r09_b6_b9_public_api.cpp
echo "--- pass=$pass fail=$fail"
[ "$fail" -eq 0 ]
