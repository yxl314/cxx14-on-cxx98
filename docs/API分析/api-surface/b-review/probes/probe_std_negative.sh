#!/usr/bin/env bash
# 1.0.8 B 收口探针（runtime）：std C++14 负向面 vs cxx14 扩展面的编译证据。
#
# 期望（编译失败 = std 无该成员/已 deleted；编译通过 = cxx14 侧扩展/转移可用）：
#   std future::swap / shared_future::swap        → 无成员（B：本库非标准扩展）
#   std future 拷贝构造 / 拷贝赋值                 → deleted（B：本库 ctor 转移；assign 已封印=A）
#   cxx14 future::swap / shared_future::swap      → 编译通过（扩展）
#   cxx14 future 拷贝构造                          → 编译通过（B 转移）；拷贝赋值 → 编译失败（封印）
#
# 用法：bash docs/API分析/api-surface/b-review/probes/probe_std_negative.sh [repo_root]
set -u
REPO="${1:-.}"
INC="$REPO/include"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

fail=0
check_fail() { # $1=key $2=compiler $3=source
  if ! $2 -c "$3" -o "$TMP/out.o" >/dev/null 2>&1; then
    echo "EXPECT-COMPILE-FAIL $1 PASS"
  else
    echo "EXPECT-COMPILE-FAIL $1 FAIL (unexpectedly compiled)"
    fail=1
  fi
}
check_ok() { # $1=key $2=compiler $3=source
  if $2 -c "$3" -o "$TMP/out.o" >/dev/null 2>&1; then
    echo "EXPECT-COMPILE-OK   $1 PASS"
  else
    echo "EXPECT-COMPILE-OK   $1 FAIL (unexpectedly rejected)"
    fail=1
  fi
}

cat > "$TMP/std_swap.cpp" <<'EOF'
#include <future>
int main() { std::future<int> a, b; a.swap(b); std::shared_future<int> c, d; c.swap(d); }
EOF
cat > "$TMP/std_future_copy.cpp" <<'EOF'
#include <future>
int main() { std::future<int> a; std::future<int> b(a); a = b; }
EOF
cat > "$TMP/cxx14_swap.cpp" <<EOF
#include <cxx14/concurrency/concurrency.hpp>
int main() { cxx14::future<int> a, b; a.swap(b); cxx14::shared_future<int> c, d; c.swap(d); }
EOF
cat > "$TMP/cxx14_copy_ctor.cpp" <<EOF
#include <cxx14/concurrency/concurrency.hpp>
int main() { cxx14::future<int> a; cxx14::future<int> b(a); return b.valid() ? 0 : 0; }
EOF
cat > "$TMP/cxx14_copy_assign.cpp" <<EOF
#include <cxx14/concurrency/concurrency.hpp>
int main() { cxx14::future<int> a, b; a = b; }
EOF

check_fail "std.future.swap-absent" "g++ -std=c++14" "$TMP/std_swap.cpp"
check_fail "std.future.copy-deleted" "g++ -std=c++14" "$TMP/std_future_copy.cpp"
check_ok   "cxx14.future.swap-extension" "g++ -std=c++98 -pedantic-errors -I$INC" "$TMP/cxx14_swap.cpp"
check_ok   "cxx14.future.copy-ctor-transfer" "g++ -std=c++98 -pedantic-errors -I$INC" "$TMP/cxx14_copy_ctor.cpp"
check_fail "cxx14.future.copy-assign-sealed" "g++ -std=c++98 -pedantic-errors -I$INC" "$TMP/cxx14_copy_assign.cpp"

echo "SUMMARY failures=$fail"
exit "$fail"
