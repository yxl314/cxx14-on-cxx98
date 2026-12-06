#!/bin/bash
# ===========================================================================
# probe_stdref36.sh —— 逐条编译 36 个 oracle 参考侧资产（*.cpp 在
#   src/tests/unit/<模块>/oracle/ 下），用于验证某编译器/某位宽是否具备
#   「C++14 参考侧」能力；可选再做「链接 + 真运行」抽样。
#
# 用法:
#   bash probe_stdref36.sh <repo树> <编译器> <std旗标> [额外旗标...]
# 例:
#   bash probe_stdref36.sh ~/cxx14-matrix/tree-skip /usr/local/bin/g++-9 -std=c++14 -m32
#   bash probe_stdref36.sh ~/cxx14-matrix/tree-skip g++ -std=c++1y -m32
#   bash probe_stdref36.sh ~/cxx14-matrix/tree-skip clang++ -std=c++14
#
# 输出: SUMMARY ok=N fail=M total=36；失败逐条打印首个 error 行。
# 注：链接+运行验证建议直接用真实矩阵组（runner 会把每个 stdref 与对应产品
#     TU 配对链接并跑 gtest），单独链接 stdref 会缺产品 TU 定义的符号
#     （例：variadic 的 vtest::variadic_target::ctor_calls）。
# ===========================================================================
set -u
TREE="${1:?repo树路径(含 src/) required}"
CXX="${2:?编译器 required}"
STD="${3:?std 旗标 required (如 -std=c++14)}"
shift 3
OUT="${OUT:-/tmp/probe_stdref36}"
rm -rf "$OUT"; mkdir -p "$OUT"
ok=0; fail=0
for f in "$TREE"/src/tests/unit/*/oracle/*_stdref.cpp; do
  [ -f "$f" ] || continue
  mod=$(basename "$(dirname "$(dirname "$f")")")
  rel="${mod}_$(basename "$f" .cpp)"
  if "$CXX" "$STD" -O2 -Wall -Wextra -pedantic "$@" \
        -I "$(dirname "$f")" -c "$f" -o "$OUT/$rel.o" > "$OUT/$rel.log" 2>&1; then
    ok=$((ok+1))
  else
    fail=$((fail+1))
    echo "FAIL $rel :: $(grep -m1 -E 'error:|错误：' "$OUT/$rel.log" | cut -c1-200)"
  fi
done
echo "SUMMARY cxx=$CXX std=$STD extra='$*' ok=$ok fail=$fail total=$((ok+fail))"
[ "$fail" -eq 0 ] && exit 0 || exit 1
