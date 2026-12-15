#!/usr/bin/env bash
# 1.0.8 B 收口（meta 组）可观察语义差分复现（只读；需要 g++）。
#
#   functional_constructibility.cpp：376 例 function 模板构造/赋值 SFINAE，
#       C++98+cxx14 vs C++14+std → 期望 0 差异。
#   move_semantics.cpp：exchange/swap 可观察状态与返回值，
#       C++98+cxx14 vs C++14+std → 期望 0 语义差异（copy-counts 行过滤）。
#
# 用法：bash run_semantic_diffs.sh [--m32]
set -u
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../../../../.." && pwd)
inc="$repo/include"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
flags="-pedantic-errors -Wall -Wextra -Werror -O1"
extra=""
if [ "${1:-}" = "--m32" ]; then extra="-m32"; fi

build() { # name src extraflags
  g++ $extra -std="$2" $flags $4 -I"$inc" -o "$tmp/$1" "$here/$3" || exit 1
}

build fun_cxx98 c++98 functional_constructibility.cpp ""
build fun_cxx14 c++14 functional_constructibility.cpp ""
build fun_std   c++14 functional_constructibility.cpp "-DREF"
build mv_cxx98  c++98 move_semantics.cpp ""
build mv_std    c++14 move_semantics.cpp "-DREF"

"$tmp/fun_cxx98" > "$tmp/f98.txt"
"$tmp/fun_cxx14" > "$tmp/f14.txt"
"$tmp/fun_std"   > "$tmp/fstd.txt"
"$tmp/mv_cxx98"  > "$tmp/m98.txt"
"$tmp/mv_std"    > "$tmp/mstd.txt"

fun14=$(diff "$tmp/f14.txt" "$tmp/fstd.txt" | grep -c '^[<>]' || true)
fun98=$(diff "$tmp/f98.txt" "$tmp/fstd.txt" | grep -c '^[<>]' || true)
mv98=$(diff <(grep -v '^copy-counts' "$tmp/m98.txt") \
            <(grep -v '^copy-counts' "$tmp/mstd.txt") | grep -c '^[<>]' || true)

echo "== 档位：${extra:-LP64}"
echo "== functional 构造/赋值矩阵：例数 $(grep -c '=' "$tmp/f98.txt")；C++14 档 cxx14 vs std 差异 $fun14（期望 0）；C++98 档 cxx14 vs std 差异 $fun98（期望 0）"
echo "== move exchange/swap 语义：C++98 档 cxx14 vs std 差异 $mv98（期望 0）"
[ "$fun14" = 0 ] && [ "$fun98" = 0 ] && [ "$mv98" = 0 ] && echo "RESULT: PASS" || echo "RESULT: FAIL"
