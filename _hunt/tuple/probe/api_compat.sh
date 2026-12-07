#!/usr/bin/env bash
# api_compat.sh —— C++14 tuple API 类型/返回类型兼容矩阵
#
# 每个 snippet 用 NS:: 抽象命名空间（ref: NS=std / -std=c++14；cc: NS=cxx14 /
# -std=c++98），打印 is_same/值；两侧 diff 即 API 类型缺口。
# 注意：C++98 无 decltype，统一用 GNU `__typeof__` 取类型。
set -u
REPO="${1:?repo}"
OUT="${2:-api_compat.txt}"
INC="$REPO/include"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
: > "$OUT"

WRAP='#include <cstdio>
#include <cstddef>
#ifdef USE_CXX14
#include <cxx14/cxx14.hpp>
namespace NS = cxx14;
#define MOVE(x) cxx14::move(x)
#else
#include <tuple>
#include <utility>
#include <functional>
#include <type_traits>
#include <string>
namespace NS = std;
#define MOVE(x) std::move(x)
#endif
struct Empty {};
struct Empty2 {};
struct NT { int v; NT(int x = 0) : v(x) {} NT(const NT& o) : v(o.v) {} NT& operator=(const NT& o) { v = o.v; return *this; } };
struct ExplicitOnly { int v; explicit ExplicitOnly(int x) : v(x) {} };
struct Cmp { int v; Cmp(int x) : v(x) {} };
inline bool operator<(const Cmp& a, const Cmp& b) { return a.v < b.v; }
inline bool operator==(const Cmp& a, const Cmp& b) { return a.v == b.v; }
template <class A, class B> int same() { return NS::is_same<A, B>::value ? 1 : 0; }
'

emit() { # name body
  local name="$1" body="$2"
  { printf '%s\n' "$WRAP"; printf 'int main(){ %s return 0; }\n' "$body"; } > "$TMP/t.cpp"
  if g++ -std=c++14 -O0 -fsyntax-only "$TMP/t.cpp" 2>"$TMP/r.err"; then r=OK; else r=FAIL; fi
  if g++ -std=c++98 -DUSE_CXX14 -O0 -I "$INC" -fsyntax-only "$TMP/t.cpp" 2>"$TMP/c.err"; then c=OK; else c=FAIL; fi
  printf '%-42s ref=%-4s cc=%-4s\n' "$name" "$r" "$c" | tee -a "$OUT"
  if [ "$r" = OK ] && [ "$c" = OK ]; then
    g++ -std=c++14 -O0 -o "$TMP/r" "$TMP/t.cpp" 2>/dev/null && "$TMP/r" > "$TMP/r.out" 2>&1
    g++ -std=c++98 -DUSE_CXX14 -O0 -I "$INC" -o "$TMP/c" "$TMP/t.cpp" 2>/dev/null && "$TMP/c" > "$TMP/c.out" 2>&1
    if diff -q "$TMP/r.out" "$TMP/c.out" >/dev/null; then
      sed 's/^/    same: /' "$TMP/r.out" | tee -a "$OUT"
    else
      echo "    DIFF:" | tee -a "$OUT"
      diff "$TMP/r.out" "$TMP/c.out" | sed 's/^/      /' | tee -a "$OUT"
    fi
  else
    grep -m1 'error:' "$TMP/r.err" 2>/dev/null | sed 's/^/    ref: /' | tee -a "$OUT" >/dev/null
    grep -m1 'error:' "$TMP/c.err" 2>/dev/null | sed 's/^/    cc : /' | tee -a "$OUT" >/dev/null
  fi
}

# ---- get 返回类型 ----
emit get0_lvalue_type 'NS::tuple<int, double> t(1, 2.0); (void)t; printf("%d\n", same<__typeof__(NS::get<0>(t)), int&>());'
emit get1_lvalue_type 'NS::tuple<int, double> t(1, 2.0); (void)t; printf("%d\n", same<__typeof__(NS::get<1>(t)), double&>());'
emit get0_const_type 'const NS::tuple<int, double> t(1, 2.0); (void)t; printf("%d\n", same<__typeof__(NS::get<0>(t)), const int&>());'
emit get0_rvalue_type 'NS::tuple<int, double> t(1, 2.0); (void)t; printf("%d\n", same<__typeof__(NS::get<0>(MOVE(t))), int&&>());'
emit get_ref_element 'int x = 7; NS::tuple<int&> t(x); printf("%d\n", same<__typeof__(NS::get<0>(t)), int&>());'
emit get_by_type 'NS::tuple<int, double> t(1, 2.0); (void)t; printf("%d\n", same<__typeof__(NS::get<double>(t)), double&>());'
emit get_by_type_const 'const NS::tuple<int, double> t(1, 2.0); (void)t; printf("%d\n", same<__typeof__(NS::get<double>(t)), const double&>());'
emit get_index7 'NS::tuple<int,int,int,int,int,int,int,int> t(1,2,3,4,5,6,7,8); printf("%d\n", NS::get<7>(t)); (void)t;'
emit get_index7_type 'NS::tuple<int,int,int,int,int,int,int,char> t(1,2,3,4,5,6,7,"x"[0]); (void)t; printf("%d\n", same<__typeof__(NS::get<7>(t)), char&>());'

# ---- tuple_element / tuple_size ----
emit elem0_type 'printf("%d\n", same<typename NS::tuple_element<0, NS::tuple<int,char,double> >::type, int>());'
emit elem2_type 'printf("%d\n", same<typename NS::tuple_element<2, NS::tuple<int,char,double> >::type, double>());'
emit elem_ref_type 'printf("%d\n", same<typename NS::tuple_element<0, NS::tuple<int&> >::type, int&>());'
emit elem_const_type 'printf("%d\n", same<typename NS::tuple_element<0, const NS::tuple<int> >::type, const int>());'
emit size_empty 'printf("%zu %zu\n", (size_t)NS::tuple_size<NS::tuple<> >::value, (size_t)NS::tuple_size<const NS::tuple<> >::value);'
emit size_three 'printf("%zu %zu\n", (size_t)NS::tuple_size<NS::tuple<int,char,double> >::value, (size_t)NS::tuple_size<const NS::tuple<int,char,double> >::value);'
emit size_pair 'printf("%zu\n", (size_t)NS::tuple_size<NS::pair<int,char> >::value);'
emit elem_pair 'printf("%d\n", same<typename NS::tuple_element<1, NS::pair<int,char> >::type, char>());'

# ---- make_tuple 类型/decay ----
emit make_types 'printf("%d\n", same<__typeof__(NS::make_tuple(1, 2.0, "c"[0])), NS::tuple<int,double,char> >());'
emit make_literal_decay 'printf("%d\n", same<__typeof__(NS::make_tuple("abc")), NS::tuple<const char*> >());'
emit make_array_decay 'char a[3] = {1,2,0}; (void)a; printf("%d\n", same<__typeof__(NS::make_tuple(a)), NS::tuple<char*> >());'
emit make_ref_decay 'int x = 1; (void)x; printf("%d\n", same<__typeof__(NS::make_tuple(NS::ref(x))), NS::tuple<int&> >());'
emit make_move_value 'int x = 1; (void)x; printf("%d\n", same<__typeof__(NS::make_tuple(MOVE(x))), NS::tuple<int> >());'
emit make_empty 'printf("%zu\n", sizeof(NS::make_tuple()));'
emit make_arity8 'NS::make_tuple(1,2,3,4,5,6,7,8); printf("ok\n");'
emit make_values 'NS::tuple<int,double> t = NS::make_tuple(1, 2.5); printf("%d %.1f\n", NS::get<0>(t), NS::get<1>(t));'

# ---- tie / forward_as_tuple / ignore ----
emit tie_types 'int a = 1; double b = 2; (void)a; (void)b; printf("%d\n", same<__typeof__(NS::tie(a, b)), NS::tuple<int&, double&> >());'
emit tie_assign 'int a = 0; double b = 0; NS::tie(a, b) = NS::make_tuple(3, 4.5); printf("%d %.1f\n", a, b);'
emit tie_ignore 'int a = 0; NS::tie(a, NS::ignore) = NS::make_tuple(5, 6); printf("%d\n", a);'
emit ignore_assign 'NS::ignore = 42; printf("ok\n");'
emit fwd_tuple_types 'int a = 1; double b = 2; (void)a; (void)b; printf("%d\n", same<__typeof__(NS::forward_as_tuple(a, b)), NS::tuple<int&, double&> >());'

# ---- tuple_cat ----
emit cat_two 'NS::tuple<int> a(1); NS::tuple<char> b("x"[0]); (void)a; (void)b; printf("%d\n", same<__typeof__(NS::tuple_cat(a, b)), NS::tuple<int,char> >());'
emit cat_ref 'int x = 1; NS::tuple<int&> a(x); (void)x; printf("%d\n", same<__typeof__(NS::tuple_cat(a)), NS::tuple<int&> >());'
emit cat_const_ref 'const int x = 1; NS::tuple<const int&> a(x); (void)x; printf("%d\n", same<__typeof__(NS::tuple_cat(a)), NS::tuple<const int&> >());'
emit cat_empty 'NS::tuple<> a; NS::tuple<int> b(1); (void)a; (void)b; printf("%zu\n", sizeof(NS::tuple_cat(a, b)));'
emit cat_zero 'printf("%zu\n", sizeof(NS::tuple_cat()));'
emit cat_values 'NS::tuple<int,char> a(1, "x"[0]); NS::tuple<double> b(2.5); NS::tuple<int,char,double> c = NS::tuple_cat(a, b); printf("%d %c %.1f\n", NS::get<0>(c), NS::get<1>(c), NS::get<2>(c));'

# ---- 比较 / swap ----
emit cmp_returns 'NS::tuple<int> a(1), b(2); printf("%d %d %d %d %d %d\n", (int)(a==b), (int)(a!=b), (int)(a<b), (int)(a<=b), (int)(a>b), (int)(a>=b));'
emit cmp_custom 'NS::tuple<Cmp,Cmp> a(Cmp(1), Cmp(2)), b(Cmp(1), Cmp(3)); printf("%d %d\n", (int)(a < b), (int)(a == b));'
emit swap_member 'NS::tuple<int,double> a(1, 2.0), b(3, 4.0); a.swap(b); printf("%d %.1f\n", NS::get<0>(a), NS::get<1>(b));'
emit swap_free 'NS::tuple<int,double> a(1, 2.0), b(3, 4.0); NS::swap(a, b); printf("%d %.1f\n", NS::get<0>(a), NS::get<1>(b));'
emit swap_empty 'NS::tuple<> a, b; a.swap(b); NS::swap(a, b); printf("ok\n");'

# ---- pair 互操作 ----
emit pair_to_tuple 'NS::pair<int,double> p(1, 2.0); NS::tuple<int,double> t(p); printf("%d %.1f\n", NS::get<0>(t), NS::get<1>(t));'
emit pair_assign_tuple 'NS::pair<int,double> p(1, 2.0); NS::tuple<int,double> t; t = p; printf("%d %.1f\n", NS::get<0>(t), NS::get<1>(t));'
emit pair_get 'NS::pair<int,double> p(1, 2.0); NS::get<0>(p) = 7; printf("%d\n", p.first);'
emit pair_swap 'NS::pair<int,double> a(1, 2.0), b(3, 4.0); NS::swap(a, b); printf("%d %.1f\n", a.first, b.second);'
emit pair_piecewise 'NS::pair<NS::tuple<int,int>, double> p(NS::piecewise_construct, NS::make_tuple(1, 2), NS::make_tuple(3.0)); printf("%d %d %.1f\n", NS::get<0>(NS::get<0>(p)), NS::get<1>(NS::get<0>(p)), NS::get<1>(p));'
emit piecewise_visible 'NS::piecewise_construct_t pc = NS::piecewise_construct; (void)pc; printf("ok\n");'

# ---- 引用/const/EBO ----
emit ref_element_identity 'int x = 5; NS::tuple<int&> t(x); NS::get<0>(t) = 9; printf("%d %d\n", x, NS::get<0>(t));'
emit ref_element_copy 'int x = 5; NS::tuple<int&> a(x); NS::tuple<int&> b(a); b = a; NS::get<0>(b) = 6; printf("%d\n", x);'
emit const_element 'NS::tuple<const int> t(3); printf("%d\n", NS::get<0>(t));'
emit ebo_type 'printf("%d %d\n", (int)(sizeof(NS::tuple<Empty, int>) == sizeof(int)), (int)(sizeof(NS::tuple<Empty, Empty2>) >= 1));'
emit empty_tuple_size 'printf("%zu\n", sizeof(NS::tuple<>));'
emit nested_tuple 'NS::tuple<NS::tuple<int,char>, double> t(NS::make_tuple(1, "x"[0]), 2.0); printf("%d %c %.1f\n", NS::get<0>(NS::get<0>(t)), NS::get<1>(NS::get<0>(t)), NS::get<1>(t));'

# ---- 转换构造 explicit 语义（C++14 条件 explicit）----
emit convert_implicit_ok 'NS::tuple<int> t = NS::make_tuple(1); (void)t; printf("ok\n");'
emit convert_explicit_reject 'NS::tuple<ExplicitOnly> t = NS::make_tuple(1); (void)t; printf("ok\n");'
emit convert_explicit_direct 'NS::tuple<ExplicitOnly> t(NS::make_tuple(1)); (void)t; printf("ok\n");'
emit elementwise_implicit1 'NS::tuple<int> t = 1; (void)t; printf("ok\n");'
emit copy_ctor_implicit 'NS::tuple<int> a(1); NS::tuple<int> b = a; (void)b; printf("ok\n");'
emit convert_narrowing 'NS::tuple<char> t = NS::make_tuple(300); (void)t; printf("%d\n", (int)NS::get<0>(t));'
emit convert_diff_arity 'NS::tuple<int> a(1); NS::tuple<int,int> b(a, a); (void)b; printf("ok\n");'

# ---- C 类：constexpr（C++98 无）----
emit constexpr_tuple 'constexpr NS::tuple<int> t(1); (void)t; printf("ok\n");'
