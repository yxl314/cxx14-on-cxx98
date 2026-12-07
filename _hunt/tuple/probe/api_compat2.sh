#!/usr/bin/env bash
set -u
REPO="${1:?repo}"; OUT="${2:-api_compat2.txt}"; INC="$REPO/include"; TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT; : > "$OUT"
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
namespace NS = std;
#define MOVE(x) std::move(x)
#endif
struct E {};
template <class A, class B> int same() { return NS::is_same<A, B>::value ? 1 : 0; }
'
emit(){ local name="$1" body="$2"; { printf '%s\n' "$WRAP"; printf 'int main(){ %s return 0; }\n' "$body"; } > "$TMP/t.cpp";
  if g++ -std=c++14 -O0 -fsyntax-only "$TMP/t.cpp" 2>"$TMP/r.err"; then r=OK; else r=FAIL; fi
  if g++ -std=c++98 -DUSE_CXX14 -O0 -I "$INC" -fsyntax-only "$TMP/t.cpp" 2>"$TMP/c.err"; then c=OK; else c=FAIL; fi
  printf '%-42s ref=%-4s cc=%-4s\n' "$name" "$r" "$c" | tee -a "$OUT"
  if [ "$r" = OK ] && [ "$c" = OK ]; then
    g++ -std=c++14 -O0 -o "$TMP/r" "$TMP/t.cpp" 2>/dev/null && "$TMP/r" > "$TMP/r.out" 2>&1
    g++ -std=c++98 -DUSE_CXX14 -O0 -I "$INC" -o "$TMP/c" "$TMP/t.cpp" 2>/dev/null && "$TMP/c" > "$TMP/c.out" 2>&1
    if diff -q "$TMP/r.out" "$TMP/c.out" >/dev/null; then sed 's/^/    same: /' "$TMP/r.out" | tee -a "$OUT"; else echo "    DIFF:" | tee -a "$OUT"; diff "$TMP/r.out" "$TMP/c.out" | sed 's/^/      /' | tee -a "$OUT"; fi
  else
    grep -m1 'error:' "$TMP/r.err" 2>/dev/null | sed 's/^/    ref: /' | tee -a "$OUT" >/dev/null
    grep -m1 'error:' "$TMP/c.err" 2>/dev/null | sed 's/^/    cc : /' | tee -a "$OUT" >/dev/null
  fi }
# 转换语义
emit convert_copy_init_1 'NS::tuple<long> t = NS::make_tuple(1); (void)t; printf("ok\n");'
emit convert_copy_init_2 'NS::tuple<long,float> t = NS::make_tuple(1, 2.5); (void)t; printf("ok\n");'
emit convert_assign_1 'NS::tuple<int> a(1); NS::tuple<long> b(0); b = a; printf("%ld\n", NS::get<0>(b));'
emit convert_assign_2 'NS::tuple<int,double> a(1,2.5); NS::tuple<long,float> b(0,0); b = a; printf("%ld\n", NS::get<0>(b));'
emit pair_copy_init 'NS::tuple<int,double> t = NS::make_pair(1, 2.5); (void)t; printf("ok\n");'
emit pair_copy_init_init 'NS::tuple<int,double> t(NS::make_pair(1, 2.5)); (void)t; printf("ok\n");'
emit pair_assign 'NS::tuple<int,double> t; t = NS::make_pair(1, 2.5); (void)t; printf("ok\n");'
# 比较：不同元素类型 / 引用元素
emit cmp_diff_types 'NS::tuple<int> a(1); NS::tuple<long> b(1); printf("%d\n", (int)(a == b));'
emit cmp_ref_elements 'int x = 1, y = 2; NS::tuple<int&> a(x); NS::tuple<int&> b(y); printf("%d %d\n", (int)(a < b), (int)(a == b));'
emit cmp_const_elements 'NS::tuple<const int> a(1), b(2); printf("%d\n", (int)(a < b));'
emit cmp_nested 'NS::tuple<NS::tuple<int> > a(NS::make_tuple(1)), b(NS::make_tuple(2)); printf("%d\n", (int)(a < b));'
# tuple_size / tuple_element volatile
emit tuple_size_volatile 'printf("%zu\n", (size_t)NS::tuple_size<volatile NS::tuple<int,char> >::value);'
emit tuple_element_volatile 'printf("%d\n", same<typename NS::tuple_element<0, volatile NS::tuple<int> >::type, volatile int>());'
emit tuple_element_pair_volatile 'printf("%d\n", same<typename NS::tuple_element<0, volatile NS::pair<int,char> >::type, volatile int>());'
# tuple<> 的 tag 移动（R2-TUPLE-005 已登记待修）
emit empty_tag_move 'NS::tuple<> a; NS::tuple<> b(MOVE(a)); (void)b; printf("ok\n");'
emit empty_swap 'NS::tuple<> a, b; a.swap(b); printf("ok\n");'
# get 各种形态
emit get_const_tag 'const NS::tuple<int> t(1); (void)t; printf("%d\n", NS::get<0>(t));'
emit get_tag_lvalue 'NS::tuple<int> t(1); (void)t; printf("%d\n", NS::get<0>(NS::move(t)));'
emit get8 'NS::tuple<int,int,int,int,int,int,int,char> t(1,2,3,4,5,6,7,"z"[0]); printf("%d\n", (int)NS::get<7>(t));'
# tuple_cat 边界（R2-TUPLE-004 pair/array 源）
emit cat_nested 'NS::tuple<NS::tuple<int> > a(NS::make_tuple(1)); NS::tuple<char> b("x"[0]); NS::tuple<NS::tuple<int>,char> c = NS::tuple_cat(a,b); printf("%d %c\n", NS::get<0>(NS::get<0>(c)), NS::get<1>(c));'
emit cat_lvalue_twice 'NS::tuple<int> a(1); NS::tuple<int, int> b = NS::tuple_cat(a, a); printf("%d %d\n", NS::get<0>(b), NS::get<1>(b));'
# 8 元全家族
emit arity8_construct 'NS::tuple<int,char,long,float,double,short,unsigned,char> t(1,"a"[0],2L,3.0f,4.0,5,"b"[0],"c"[0]); NS::tuple<int,char,long,float,double,short,unsigned,char> u(t); u = t; (void)u; printf("ok\n");'
emit arity8_compare 'NS::tuple<int,int,int,int,int,int,int,int> a(1,1,1,1,1,1,1,1), b(1,1,1,1,1,1,1,2); printf("%d\n", (int)(a < b));'
emit arity8_swap 'NS::tuple<int,int,int,int,int,int,int,int> a(1,1,1,1,1,1,1,1), b(2,2,2,2,2,2,2,2); a.swap(b); printf("%d\n", NS::get<7>(a));'
# make_tuple 引用/const
emit make_const_ref 'const int x = 1; (void)x; NS::tuple<const int&> t = NS::make_tuple(NS::cref(x)); (void)t; printf("ok\n");'
emit make_pair_like 'struct P { int a; double b; }; NS::pair<int,double> p = NS::make_pair(1, 2.0); NS::tuple<int,double> t(p); (void)t; printf("ok\n");'
