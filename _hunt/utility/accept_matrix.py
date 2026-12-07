#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""accept_matrix.py —— utility 模块接受性/语义编译差分（cxx14 C++98 vs std C++17）。"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
WORK = os.path.join(REPO, '_hunt', 'utility', 'accept_matrix')
os.makedirs(WORK, exist_ok=True)

COMMON = r'''
#include <cstddef>
#include <utility>
#ifdef CXX14_MODE
# include <cxx14/utility/utility.hpp>
# include <cxx14/utility/index_sequence.hpp>
# include <cxx14/functional/functional.hpp>
namespace mv = cxx14;
# define MOVE(x) mv::move(x)
# define REF(x) mv::reference_wrapper<int>(x)
# define CREF(x) mv::reference_wrapper<const int>(x)
#else
# include <type_traits>
# include <functional>
namespace mv = std;
# define MOVE(x) std::move(x)
# define REF(x) std::ref(x)
# define CREF(x) std::cref(x)
#endif

typedef long long LL;
typedef unsigned long long ULL;

struct Widget
{
  int v;
  explicit Widget(int x) : v(x) {}
  Widget(const Widget &o) : v(o.v) {}
  Widget &operator=(const Widget &o) { v = o.v; return *this; }
  bool operator<(const Widget &o) const { return v < o.v; }
#ifdef CXX14_MODE
  Widget(const mv::tag<Widget> &o) : v(o.get().v) { o.get().v = -1; }
  Widget &operator=(const mv::tag<Widget> &o) { v = o.get().v; o.get().v = -1; return *this; }
#else
  Widget(Widget &&o) noexcept : v(o.v) { o.v = -1; }
  Widget &operator=(Widget &&o) noexcept { v = o.v; o.v = -1; return *this; }
#endif
};
struct NoCopy { int v; explicit NoCopy(int x) : v(x) {} private: NoCopy(const NoCopy &); NoCopy &operator=(const NoCopy &); };
struct MoveOnly
{
  int v;
  explicit MoveOnly(int x) : v(x) {}
#ifdef CXX14_MODE
  MoveOnly(const mv::tag<MoveOnly> &o) : v(o.get().v) { o.get().v = -1; }
  MoveOnly &operator=(const mv::tag<MoveOnly> &o) { v = o.get().v; o.get().v = -1; return *this; }
#else
  MoveOnly(MoveOnly &&o) noexcept : v(o.v) { o.v = -1; }
  MoveOnly &operator=(MoveOnly &&o) noexcept { v = o.v; o.v = -1; return *this; }
#endif
private: MoveOnly(const MoveOnly &); MoveOnly &operator=(const MoveOnly &);
};
// 有 tag 移动构造（explicit）+ 仅拷贝赋值：std::swap/std::exchange 可用
struct ExplicitTagCopyAssign
{
  int v;
  explicit ExplicitTagCopyAssign(int x) : v(x) {}
  ExplicitTagCopyAssign(const ExplicitTagCopyAssign &o) : v(o.v) {}
  ExplicitTagCopyAssign &operator=(const ExplicitTagCopyAssign &o) { v = o.v; return *this; }
#ifdef CXX14_MODE
  explicit ExplicitTagCopyAssign(const mv::tag<ExplicitTagCopyAssign> &o) : v(o.get().v) { o.get().v = -1; }
#else
  ExplicitTagCopyAssign(ExplicitTagCopyAssign &&o) noexcept : v(o.v) { o.v = -1; }
#endif
};
struct Base { int b; Base() : b(1) {} };
struct Derived : Base { Derived() { b = 2; } };
struct ExplicitCtor { int v; explicit ExplicitCtor(int x) : v(x) {} };
struct NoDef { explicit NoDef(int) {} };
int free_fn(int) { return 0; }
'''

CASES = [
    # ---- pair 构造/赋值/转换 ----
    ('pair_default', 'mv::pair<int, int> p; (void)p;'),
    ('pair_two_arg', 'mv::pair<int, int> p(1, 2); (void)p;'),
    ('pair_copy', 'mv::pair<int, int> a(1, 2); mv::pair<int, int> b(a); (void)b;'),
    ('pair_copy_nocopy', 'mv::pair<NoCopy, int> a(NoCopy(1), 2); mv::pair<NoCopy, int> b(a); (void)b;'),
    ('pair_convert_implicit', 'mv::pair<Derived, int> a; mv::pair<Base, int> b(a); (void)b;'),
    ('pair_convert_explicit', 'mv::pair<int, int> a(1, 2); mv::pair<ExplicitCtor, int> b(a); (void)b;'),
    ('pair_convert_reverse_rejected', 'mv::pair<Base, int> a; mv::pair<Derived, int> b(a); (void)b;'),
    ('pair_ref_ctor', 'int x = 1; mv::pair<int &, int> p(x, 2); (void)p;'),
    ('pair_ref_copy', 'int x = 1; mv::pair<int &, int> a(x, 2); mv::pair<int &, int> b(a); (void)b;'),
    ('pair_const_ref_ctor', 'const int x = 1; mv::pair<const int &, int> p(x, 2); (void)p;'),
    ('pair_assign', 'mv::pair<int, int> a(1, 2), b(3, 4); a = b; (void)a;'),
    ('pair_assign_const_rejected', 'mv::pair<const int, int> a(1, 2), b(3, 4); a = b;'),
    ('pair_std_interop_ctor', 'mv::pair<int, int> p = std::make_pair(1, 2); (void)p;'),
    ('pair_std_interop_assign', 'mv::pair<int, int> p; p = std::make_pair(1, 2); (void)p;'),
    ('pair_tag_ctor', '''#ifdef CXX14_MODE
      mv::pair<Widget, int> p(MOVE(*(Widget *)0), 2); (void)p;
#else
      mv::pair<Widget, int> p(Widget(1), 2); (void)p;
#endif'''),
    ('pair_moveonly_tag_ctor', '''#ifdef CXX14_MODE
      mv::pair<MoveOnly, int> p(MOVE(*(MoveOnly *)0), 2); (void)p;
#else
      mv::pair<MoveOnly, int> p(MoveOnly(1), 2); (void)p;
#endif'''),
    ('pair_default_nodef', '(void)mv::is_default_constructible<mv::pair<NoDef, int> >::value;'),

    # ---- get / tuple 接口 ----
    ('get_mutable', 'mv::pair<int, int> p(1, 2); int &r = mv::get<0>(p); (void)r;'),
    ('get_const', 'const mv::pair<int, int> p(1, 2); const int &r = mv::get<1>(p); (void)r;'),
    ('get_ref_element', 'int x = 1; mv::pair<int &, int> p(x, 2); int &r = mv::get<0>(p); (void)r;'),
    ('get_const_ref_element', 'int x = 1; const mv::pair<int &, int> p(x, 2); int &r = mv::get<0>(p); (void)r;'),
    ('get_out_of_range_rejected', 'mv::pair<int, int> p(1, 2); (void)mv::get<2>(p);'),
    ('tuple_size_const', 'typedef const mv::pair<int, int> P; (void)mv::tuple_size<P>::value;'),
    ('tuple_element_cv', 'typedef const mv::pair<int, int> P; (void)sizeof(typename mv::tuple_element<0, P>::type);'),

    # ---- swap ----
    ('swap_pair_member', 'mv::pair<int, int> a(1, 2), b(3, 4); a.swap(b);'),
    ('swap_pair_free', 'mv::pair<int, int> a(1, 2), b(3, 4); mv::swap(a, b);'),
    ('swap_pair_using_std', 'mv::pair<int, int> a(1, 2), b(3, 4); using std::swap; swap(a, b);'),
    ('swap_pair_ref_elem', 'int x = 1, y = 2; mv::pair<int &, int> a(x, 1), b(y, 2); a.swap(b);'),
    ('swap_pair_moveonly', '''#ifdef CXX14_MODE
      mv::pair<MoveOnly, int> a(MOVE(*(MoveOnly *)0), 1); mv::pair<MoveOnly, int> b(MOVE(*(MoveOnly *)0), 2); a.swap(b);
#else
      mv::pair<MoveOnly, int> a(MoveOnly(1), 1); mv::pair<MoveOnly, int> b(MoveOnly(2), 2); a.swap(b);
#endif'''),
    ('swap_pair_explicit_tag_copyassign', '''#ifdef CXX14_MODE
      mv::pair<ExplicitTagCopyAssign, int> a(MOVE(*(ExplicitTagCopyAssign *)0), 1);
      mv::pair<ExplicitTagCopyAssign, int> b(MOVE(*(ExplicitTagCopyAssign *)0), 2); a.swap(b);
#else
      mv::pair<ExplicitTagCopyAssign, int> a(ExplicitTagCopyAssign(1), 1);
      mv::pair<ExplicitTagCopyAssign, int> b(ExplicitTagCopyAssign(2), 2); a.swap(b);
#endif'''),
    ('swap_scalar_rejected', 'int a = 1, b = 2; mv::swap(a, b);'),
    ('swap_array_pair', 'mv::pair<int, int> a[2] = {mv::pair<int, int>(1, 2), mv::pair<int, int>(3, 4)}; mv::pair<int, int> b[2] = {mv::pair<int, int>(5, 6), mv::pair<int, int>(7, 8)}; mv::swap(a, b);'),

    # ---- 比较 ----
    ('compare_pair', 'mv::pair<int, int> a(1, 2), b(1, 3); (void)(a == b); (void)(a != b); (void)(a < b); (void)(a <= b); (void)(a > b); (void)(a >= b);'),
    ('compare_ref_pair', 'int x = 1, y = 1; mv::pair<int &, int> a(x, 2), b(y, 3); (void)(a == b); (void)(a < b);'),
    ('compare_mixed_types_rejected', 'mv::pair<int, int> a(1, 2); mv::pair<long, int> b(1, 2); (void)(a == b);'),

    # ---- make_pair ----
    ('make_pair_plain', 'mv::pair<int, int> p = mv::make_pair(1, 2); (void)p;'),
    ('make_pair_ref', 'int x = 1; mv::pair<int &, int> p = mv::make_pair(REF(x), 2); (void)p;'),
    ('make_pair_cref', 'const int x = 1; mv::pair<const int &, int> p = mv::make_pair(CREF(x), 2); (void)p;'),
    ('make_pair_array', 'int a[3]; mv::pair<int *, int> p = mv::make_pair(a, 1); (void)p;'),
    ('make_pair_function', 'mv::pair<int (*)(int), int> p = mv::make_pair(free_fn, 1); (void)p;'),
    ('make_pair_moveonly_rejected', '''#ifdef CXX14_MODE
      MoveOnly m(1); (void)mv::make_pair(MOVE(m), 1);
#else
      MoveOnly m(1); (void)mv::make_pair(std::move(m), 1);
#endif'''),

    # ---- exchange ----
    ('exchange_pair_copy', 'mv::pair<int, int> a(1, 2), b(3, 4); mv::pair<int, int> old = mv::exchange(a, b); (void)old;'),
    ('exchange_pair_self', 'mv::pair<int, int> a(1, 2); mv::pair<int, int> old = mv::exchange(a, a); (void)old;'),
    ('exchange_pair_tag_entry', '''#ifdef CXX14_MODE
      mv::pair<Widget, int> a(Widget(1), 2); mv::pair<Widget, int> b(Widget(3), 4);
      mv::rvalue<mv::pair<Widget, int> > old = mv::exchange(a, MOVE(b)); (void)old;
#else
      mv::pair<Widget, int> a(Widget(1), 2); mv::pair<Widget, int> b(Widget(3), 4);
      mv::pair<Widget, int> old = std::exchange(a, MOVE(b)); (void)old;
#endif'''),
    ('exchange_moveonly_pair_tag_entry', '''#ifdef CXX14_MODE
      mv::pair<MoveOnly, int> a(MOVE(*(MoveOnly *)0), 2); mv::pair<MoveOnly, int> b(MOVE(*(MoveOnly *)0), 4);
      mv::rvalue<mv::pair<MoveOnly, int> > old = mv::exchange(a, MOVE(b)); (void)old;
#else
      mv::pair<MoveOnly, int> a(MoveOnly(1), 2); mv::pair<MoveOnly, int> b(MoveOnly(3), 4);
      mv::pair<MoveOnly, int> old = std::exchange(a, MOVE(b)); (void)old;
#endif'''),
    ('exchange_scalar', 'int x = 1, y = 2; int old = mv::exchange(x, y); (void)old;'),

    # ---- piecewise / rel_ops / declval ----
    ('piecewise_type', 'mv::piecewise_construct_t t = mv::piecewise_construct; (void)t;'),
    ('piecewise_pair_ctor_rejected', 'mv::pair<int, int> p(mv::piecewise_construct, mv::pair<int, int>(1, 2), mv::pair<int, int>(3, 4)); (void)p;'),
    ('rel_ops_rejected', 'namespace r = mv::rel_ops;'),
    ('declval_forms', 'typedef __typeof__(mv::declval<int>()) T1; (void)sizeof(T1);'),

    # ---- integer_sequence ----
    ('intseq_make', '''#ifdef CXX14_MODE
      typedef mv::make_integer_sequence<int, 4>::type S; (void)mv::tuple_size<S>::value;
#else
      typedef mv::make_integer_sequence<int, 4> S; (void)S::size();
#endif'''),
    ('intseq_make_char', '''#ifdef CXX14_MODE
      typedef mv::make_integer_sequence<char, 5>::type S; (void)mv::seq_at<S, 4>::value;
#else
      typedef mv::make_integer_sequence<char, 5> S; (void)S::size();
#endif'''),
    ('intseq_make_unsigned_char', '''#ifdef CXX14_MODE
      typedef mv::make_integer_sequence<unsigned char, 200>::type S; (void)mv::seq_at<S, 199>::value;
#else
      typedef mv::make_integer_sequence<unsigned char, 200> S; (void)S::size();
#endif'''),
    ('intseq_char_overflow_rejected', 'typedef mv::make_integer_sequence<char, 200>::type S; (void)S();'),
    ('intseq_negative_rejected', 'typedef mv::make_integer_sequence<int, -1>::type S; (void)S();'),
    ('intseq_zero', '''#ifdef CXX14_MODE
      typedef mv::make_index_sequence<0>::type S; (void)mv::tuple_size<S>::value;
#else
      typedef mv::make_index_sequence<0> S; (void)S::size();
#endif'''),
    ('index_sequence_for', '''#ifdef CXX14_MODE
      typedef mv::index_sequence_for<mv::pair<int, int> >::type S; (void)mv::tuple_size<S>::value;
#else
      typedef mv::index_sequence_for<mv::pair<int, int> > S; (void)S::size();
#endif'''),
    ('seq_at_out_of_range_rejected', 'typedef mv::make_index_sequence<2>::type S; (void)mv::seq_at<S, 2>::value;'),
    ('intseq_large', '''#ifdef CXX14_MODE
      typedef mv::make_index_sequence<16384>::type S; (void)mv::tuple_size<S>::value;
#else
      typedef mv::make_index_sequence<16384> S; (void)S::size();
#endif'''),
    ('intseq_typelist_encoding', '''#ifdef CXX14_MODE
      typedef mv::typelist<mv::integral_constant<int, 4>, mv::typelist<mv::integral_constant<int, 5>, mv::null_type> > TL;
      (void)mv::tuple_size<TL>::value; (void)mv::seq_at<TL, 1>::value;
#else
      (void)0;
#endif'''),
]


def source(body):
    return COMMON + '\nint main()\n{\n  ' + body + '\n  return 0;\n}\n'


def compile_one(args):
    idx, name, body = args
    src = source(body)
    base = os.path.join(WORK, 'case_%03d_%s' % (idx, name))
    c14, cst = base + '_cxx14.cpp', base + '_std.cpp'
    with open(c14, 'w') as f:
        f.write(src)
    with open(cst, 'w') as f:
        f.write(src)
    r14 = subprocess.run(['g++', '-std=c++98', '-DCXX14_MODE', '-I' + os.path.join(REPO, 'include'), '-fsyntax-only', c14], capture_output=True, text=True)
    rst = subprocess.run(['g++', '-std=c++17', '-fsyntax-only', cst], capture_output=True, text=True)
    return (idx, name, r14.returncode == 0, rst.returncode == 0, r14.stderr or '', rst.stderr or '')


def main():
    tasks = [(i, n, b) for i, (n, b) in enumerate(CASES)]
    with ThreadPoolExecutor(max_workers=8) as ex:
        results = list(ex.map(compile_one, tasks))
    mism = [r for r in results if r[2] != r[3]]
    print('cases=%d mismatch=%d' % (len(results), len(mism)))
    with open(os.path.join(WORK, 'results.txt'), 'w') as f:
        for r in results:
            f.write('%03d %-40s cxx14=%-6s std=%-6s\n' % (r[0], r[1], 'OK' if r[2] else 'REJECT', 'OK' if r[3] else 'REJECT'))
    for r in mism:
        idx, name, a, b, e14, est = r
        print('\nMISMATCH #%03d %s  cxx14=%s std=%s' % (idx, name, 'OK' if a else 'REJECT', 'OK' if b else 'REJECT'))
        print('  cxx14: %s' % ' '.join(e14.split())[:220])
        print('  std  : %s' % ' '.join(est.split())[:220])
    return 0


if __name__ == '__main__':
    sys.exit(main())
