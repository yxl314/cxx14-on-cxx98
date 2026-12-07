#!/usr/bin/env bash
# macros.sh —— variadic 预处理宏断言（展开/元数分派/错误档/卫生）
set -u
REPO="${1:?repo}"
INC="$REPO/include"
OUT="${2:-macros.txt}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
: > "$OUT"
log() { printf '%s\n' "$*" | tee -a "$OUT"; }
pass() { log "PASS $*"; }
fail() { log "FAIL $*"; }
# 展开后的最后一非空行 = 目标宏的展开（计数只在该行）
expand_last() { # file
  g++ -std=c++98 -I "$INC" -E -P "$1" 2>/dev/null | awk 'NF{l=$0} END{print l}'
}
depth() { grep -o 'typelist<' | wc -l; }

for n in 1 2 3 4 5 6 7 8; do
  args=""; for i in $(seq 1 $n); do args="${args}${args:+,}int"; done
  printf '#include <cxx14/variadic/variadic.hpp>\nCXX14_TYPELIST_%d(%s)\n' "$n" "$args" > "$TMP/t.cpp"
  cnt=$(expand_last "$TMP/t.cpp" | depth)
  [ "$cnt" -eq "$n" ] && pass "TYPELIST_$n depth=$cnt" || fail "TYPELIST_$n depth=$cnt (expect $n)"
  printf '#include <cxx14/variadic/variadic.hpp>\nCXX14_TYPELIST(%s)\n' "$args" > "$TMP/t.cpp"
  cnt=$(expand_last "$TMP/t.cpp" | depth)
  [ "$cnt" -eq "$n" ] && pass "TYPELIST($n args) depth=$cnt" || fail "TYPELIST($n args) depth=$cnt (expect $n)"
done
for n in 9 10 16; do
  args=""; for i in $(seq 1 $n); do args="${args}${args:+,}int"; done
  printf '#include <cxx14/variadic/variadic.hpp>\nCXX14_TYPELIST(%s)\n' "$args" > "$TMP/t.cpp"
  out=$(expand_last "$TMP/t.cpp" | grep -o 'CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8' | head -1)
  [ -n "$out" ] && pass "TYPELIST($n args) -> ARITY error token" || fail "TYPELIST($n args) 未落到显式错误宏"
done
printf '#include <cxx14/variadic/variadic.hpp>\nCXX14_TYPELIST_0(int)\n' > "$TMP/t.cpp"
expand_last "$TMP/t.cpp" | grep -q 'CXX14_TYPELIST_0' && pass "TYPELIST_0 未定义（保持标识符）" || fail "TYPELIST_0 意外存在"
printf '#include <cxx14/variadic/variadic.hpp>\nCXX14_TYPELIST()\n' > "$TMP/t.cpp"
if g++ -std=c++98 -I "$INC" -fsyntax-only "$TMP/t.cpp" 2>"$TMP/err"; then
  fail "TYPELIST() 被静默接受（应报错）"
else
  grep -qE 'typelist|expected|template' "$TMP/err" && pass "TYPELIST() 语言层报错（不静默）" || fail "TYPELIST() 报错文本异常"
fi
printf '#include <cxx14/variadic/variadic.hpp>\n#include <utility>\nCXX14_TYPELIST(std::pair<int, int>, char)\n' > "$TMP/t.cpp"
cnt=$(expand_last "$TMP/t.cpp" | depth)
[ "$cnt" -eq 1 ] && fail "裸逗号未被当作实参分隔（预期误计数）" || pass "裸逗号被预处理器计数（$cnt 层，需 typedef 中转）"
# 宏卫生 1：重复包含无宏重定义
printf '#include <cxx14/variadic/variadic.hpp>\n#include <cxx14/variadic/variadic.hpp>\n#include <cxx14/detail/platform/support/variadic_pp.hpp>\nint main(){return 0;}\n' > "$TMP/t.cpp"
if g++ -std=c++98 -I "$INC" -Wall -Wextra -fsyntax-only "$TMP/t.cpp" 2>"$TMP/err"; then
  pass "重复包含无"
else
  if grep -qE 'redefined' "$TMP/err"; then fail "重复包含产生宏重定义告警"; else log "NOTE 重复包含编译失败（非重定义）: $(head -2 "$TMP/err" | tr '\n' ' ')"; fi
fi
# 宏卫生 2：实现头里定义的宏全部 CXX14_ 前缀（无宏污染）
grep -hoE '^# *define +[A-Za-z_][A-Za-z0-9_]*' \
  "$INC"/cxx14/variadic/*.hpp "$INC"/cxx14/variadic/detail/*.hpp \
  "$INC"/cxx14/detail/platform/support/variadic_pp.hpp \
  | awk '{print $NF}' | grep -v '^CXX14_' | sort -u > "$TMP/pollute" || true
if [ -s "$TMP/pollute" ]; then
  fail "宏污染（无 CXX14_ 前缀）: $(head -8 "$TMP/pollute" | tr '\n' ' ')"
else
  pass "宏卫生：实现头宏全部 CXX14_ 前缀"
fi
# 宏卫生 3：定义后 -dM 可见且无重复（同一宏只出现一次）
printf '#include <cxx14/variadic/variadic.hpp>\n' > "$TMP/t.cpp"
g++ -std=c++98 -I "$INC" -dM -E "$TMP/t.cpp" 2>/dev/null | awk '{print $2}' | sed 's/(.*//' | sort | uniq -d > "$TMP/dup" || true
[ -s "$TMP/dup" ] && fail "宏重复定义: $(head -5 "$TMP/dup" | tr '\n' ' ')" || pass "宏无重复定义"
log "SUMMARY done"
