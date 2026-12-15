#!/usr/bin/env bash
# 1.0.8 B 收口（meta 组）跨标准档差分复现（只读；需要 g++）。
#
# 三档编译同一矩阵：
#   1) C++98 档 + cxx14 公开头   —— 交付档（B 边界所在档）
#   2) C++14 档 + std 头（-DREF）—— 参考档（GCC 6.4 C++14 等价语义）
#   3) C++14 档 + cxx14 公开头   —— 标准模式档（应 0 差异）
# 差异必须恰好落在登记边界：析构族保守近似 / C++98 语义 nothrow 构造族 /
# add_rvalue_reference / i386 默认 aligned_storage 对齐；无未登记差异。
#
# 用法：bash run_cross_mode_diff.sh [--m32]
set -u
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../../../../.." && pwd)
inc="$repo/include"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
flags="-pedantic-errors -Wall -Wextra -Werror -O1"
extra=""
if [ "${1:-}" = "--m32" ]; then extra="-m32"; fi

g++ $extra -std=c++98 $flags -I"$inc" -o "$tmp/cxx98" "$here/cross_mode_driver.cpp" || exit 1
g++ $extra -std=c++14 $flags -I"$inc" -o "$tmp/cxx14m" "$here/cross_mode_driver.cpp" || exit 1
g++ $extra -std=c++14 $flags -DREF -o "$tmp/ref14" "$here/cross_mode_driver.cpp" || exit 1

"$tmp/cxx98"  > "$tmp/out98.txt"
"$tmp/cxx14m" > "$tmp/out14m.txt"
"$tmp/ref14"  > "$tmp/outref.txt"

echo "== 档位：${extra:-LP64}；输出行数 $(wc -l < "$tmp/out98.txt")"
echo "== C++14 档 cxx14 vs std 差异行数（期望 0）：$(diff "$tmp/out14m.txt" "$tmp/outref.txt" | grep -c '^[<>]')"
echo "== C++98 档 cxx14 vs std 差异行（登记 B 边界集合）："
diff "$tmp/out98.txt" "$tmp/outref.txt" | grep '^[<>]' | sed 's/^/  /'
echo "== 差异行数：$(diff "$tmp/out98.txt" "$tmp/outref.txt" | grep -c '^[<>]')（登记边界：LP64 34 / i386 30）"
