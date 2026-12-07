#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""accept_matrix.py —— move 模块接受性/语义面编译差分（cxx14 C++98 vs std C++17）。

每个 case 生成一个 TU 的 main() 片段（内部可用 #ifdef CXX14_MODE 写两侧形态），
比较「可编译 / 拒绝」；差异项对照 docs/test-contract/move.md 的 A/B/C 分类。
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
WORK = os.path.join(REPO, '_hunt', 'move', 'accept_matrix')
os.makedirs(WORK, exist_ok=True)

COMMON = r'''
#include <cstddef>
#ifdef CXX14_MODE
# include <cxx14/move/move.hpp>
namespace mv = cxx14;
# define MOVE(x) mv::move(x)
#else
# include <utility>
# include <type_traits>
namespace mv = std;
# define MOVE(x) std::move(x)
#endif

struct Widget
{
  int v;
  explicit Widget(int x) : v(x) {}
  Widget(const Widget &o) : v(o.v) {}
  Widget &operator=(const Widget &o) { v = o.v; return *this; }
#ifdef CXX14_MODE
  Widget(const mv::tag<Widget> &o) : v(o.get().v) { o.get().v = -1; }
  Widget &operator=(const mv::tag<Widget> &o) { v = o.get().v; o.get().v = -1; return *this; }
#else
  Widget(Widget &&o) noexcept : v(o.v) { o.v = -1; }
  Widget &operator=(Widget &&o) noexcept { v = o.v; o.v = -1; return *this; }
#endif
};

struct CopyOnly
{
  int v;
  explicit CopyOnly(int x) : v(x) {}
  CopyOnly(const CopyOnly &o) : v(o.v) {}
  CopyOnly &operator=(const CopyOnly &o) { v = o.v; return *this; }
};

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
private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};

// 有移动构造、但只有拷贝赋值（std::swap 可用：rvalue 经 const& 拷贝赋值）
struct MoveCtorCopyAssign
{
  int v;
  explicit MoveCtorCopyAssign(int x) : v(x) {}
  MoveCtorCopyAssign(const MoveCtorCopyAssign &o) : v(o.v) {}
  MoveCtorCopyAssign &operator=(const MoveCtorCopyAssign &o) { v = o.v; return *this; }
#ifdef CXX14_MODE
  MoveCtorCopyAssign(const mv::tag<MoveCtorCopyAssign> &o) : v(o.get().v) { o.get().v = -1; }
#else
  MoveCtorCopyAssign(MoveCtorCopyAssign &&o) noexcept : v(o.v) { o.v = -1; }
#endif
};

struct NoCopyNoMove
{
  int v;
  explicit NoCopyNoMove(int x) : v(x) {}
private:
  NoCopyNoMove(const NoCopyNoMove &);
  NoCopyNoMove &operator=(const NoCopyNoMove &);
};

struct ProxyAddr
{
  int v;
  explicit ProxyAddr(int x) : v(x) {}
  ProxyAddr *operator&() { return (ProxyAddr *)0; }
};

union U
{
  int i;
  long l;
};

enum E { E0 = 0, E1 = 1 };

void free_fn(int) {}

// 有 tag 移动构造（explicit）+ 只有拷贝赋值：std::swap 可用（rvalue 经 const& 拷贝赋值）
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

// 纯拷贝普通类（无 tag 入口）
struct PlainCopy
{
  int v;
  explicit PlainCopy(int x) : v(x) {}
};

// 移动实际可能抛（tag 移动构造抛），验证 swap 异常路径
struct ThrowingTagMove
{
  int v;
  explicit ThrowingTagMove(int x) : v(x) {}
  ThrowingTagMove(const ThrowingTagMove &o) : v(o.v) {}
  ThrowingTagMove &operator=(const ThrowingTagMove &o) { v = o.v; return *this; }
#ifdef CXX14_MODE
  ThrowingTagMove(const mv::tag<ThrowingTagMove> &o) : v(o.get().v)
  {
    if (o.get().v == 2) throw 1;
    o.get().v = -1;
  }
  ThrowingTagMove &operator=(const mv::tag<ThrowingTagMove> &o) { v = o.get().v; o.get().v = -1; return *this; }
#else
  ThrowingTagMove(ThrowingTagMove &&o) noexcept(false) : v(o.v)
  {
    if (o.v == 2) throw 1;
    o.v = -1;
  }
  ThrowingTagMove &operator=(ThrowingTagMove &&o) noexcept(false) { v = o.v; o.v = -1; return *this; }
#endif
};

// 过对齐类型（cxx14 对齐桶上限 256；此处 64）
#ifdef CXX14_MODE
struct __attribute__((aligned(64))) OverAligned
{
  int v;
  OverAligned() : v(1) {}
  OverAligned(const OverAligned &o) : v(o.v) {}
  OverAligned &operator=(const OverAligned &o) { v = o.v; return *this; }
  OverAligned(const mv::tag<OverAligned> &o) : v(o.get().v) { o.get().v = -1; }
};
#else
struct alignas(64) OverAligned
{
  int v;
  OverAligned() : v(1) {}
  OverAligned(OverAligned &&o) noexcept : v(o.v) { o.v = -1; }
};
#endif

// 自定义 nothrow_move=1 但无 tag 入口的纯拷贝类型
struct CopyNoTag
{
  int v;
  explicit CopyNoTag(int x) : v(x) {}
  CopyNoTag(const CopyNoTag &o) : v(o.v) {}
};

struct Callable { int operator()(int x) const { return x; } };
'''

CASES = [
    # ---- addressof ----
    ('addr_int', 'int x = 1; (void)mv::addressof(x);'),
    ('addr_const', 'const int x = 1; (void)mv::addressof(x);'),
    ('addr_volatile', 'volatile int x = 1; (void)mv::addressof(x);'),
    ('addr_const_volatile', 'const volatile int x = 1; (void)mv::addressof(x);'),
    ('addr_array', 'int a[3]; (void)mv::addressof(a);'),
    ('addr_function', 'void (*p)(int) = mv::addressof(free_fn); (void)p;'),
    ('addr_functor_const', 'const Callable c = Callable(); (void)mv::addressof(c);'),
    ('addr_overloaded_amp', 'ProxyAddr p(1); (void)mv::addressof(p);'),
    ('addr_rvalue_rejected', '(void)mv::addressof(Widget(1));'),

    # ---- move 入口 ----
    ('move_plain_class', '''#ifdef CXX14_MODE
      Widget w(1); mv::tag<Widget> t = MOVE(w); (void)t;
#else
      Widget w(1); Widget w2(MOVE(w)); (void)w2;
#endif'''),
    ('move_const_class', 'const Widget w(1); (void)MOVE(w);'),
    ('move_volatile_class', 'volatile Widget w(1); (void)MOVE(w);'),
    ('move_const_volatile_class', 'const volatile Widget w(1); (void)MOVE(w);'),
    ('move_union', 'U u; (void)MOVE(u);'),
    ('move_enum', 'E e = E1; (void)MOVE(e);'),
    ('move_member_ptr', 'int Widget::*pm = &Widget::v; (void)MOVE(pm);'),
    ('move_function', 'void (*p)(int) = MOVE(free_fn); (void)p;'),
    ('move_array_int', 'int a[2]; (void)MOVE(a);'),
    ('move_array_const_int', 'const int a[2] = {0,0}; (void)MOVE(a);'),
    ('move_array_volatile_int', 'volatile int a[2]; (void)MOVE(a);'),
    ('move_array_cv_int', 'const volatile int a[2]; (void)MOVE(a);'),
    ('move_copyonly', 'CopyOnly c(1); (void)MOVE(c);'),
    ('move_moveonly', 'MoveOnly m(1); (void)MOVE(m);'),
    ('consume_const_move_copyonly', 'const CopyOnly c(1); CopyOnly d(MOVE(c)); (void)d;'),
    ('consume_const_move_moveonly', 'const MoveOnly m(1); MoveOnly n(MOVE(m)); (void)n;'),
    ('consume_volatile_move', 'volatile Widget w(1); Widget x(MOVE(w)); (void)x;'),
    ('move_literal_rejected', '(void)MOVE(42);'),
    ('move_temporary_rejected', '(void)MOVE(Widget(1));'),

    # ---- tag / rvalue 载体（cxx14 形态；std 侧用等价 move 形态保持可比）----
    ('tag_idempotent', '''#ifdef CXX14_MODE
      Widget w(1); mv::tag<Widget> t = MOVE(w); mv::tag<Widget> t2 = MOVE(t); (void)t2;
#else
      Widget w(1); Widget w2(MOVE(w)); (void)w2;
#endif'''),
    ('rvalue_carrier_consume', '''#ifdef CXX14_MODE
      Widget w(1); mv::rvalue<Widget> r(MOVE(w)); Widget w2(r); (void)w2;
#else
      Widget w(1); Widget w2(MOVE(w)); (void)w2;
#endif'''),
    ('rvalue_reference_rejected', '''#ifdef CXX14_MODE
      mv::rvalue<int &> r((int &)*(int *)0); (void)r;
#else
      (void)0;
#endif'''),

    # ---- move_if_noexcept ----
    ('minoe_tag', '''#ifdef CXX14_MODE
      Widget w(1); mv::tag<Widget> t = mv::move_if_noexcept(w); (void)t;
#else
      Widget w(1); Widget w2(mv::move_if_noexcept(w)); (void)w2;
#endif'''),
    ('minoe_copyonly', 'CopyOnly c(1); const CopyOnly &r = mv::move_if_noexcept(c); (void)r;'),
    ('minoe_moveonly', '''#ifdef CXX14_MODE
      MoveOnly m(1); mv::tag<MoveOnly> t = mv::move_if_noexcept(m); (void)t;
#else
      MoveOnly m(1); MoveOnly n(mv::move_if_noexcept(m)); (void)n;
#endif'''),
    ('minoe_scalar', 'int i = 1; int j(mv::move_if_noexcept(i)); (void)j;'),
    ('minoe_array', 'int a[2] = {1,2}; (void)mv::move_if_noexcept(a);'),
    ('minoe_volatile', 'volatile int i = 1; (void)mv::move_if_noexcept(i);'),
    ('minoe_throwing_moveonly', '''#ifdef CXX14_MODE
      // 无 tag 入口且申报 nothrow_move=0 的 move-only：拷贝回退分支无法消费
      struct MO { int v; explicit MO(int x):v(x){} private: MO(const MO&); MO& operator=(const MO&);
        MO(const mv::tag<MO>& o):v(o.get().v){}
        MO& operator=(const mv::tag<MO>& o){v=o.get().v;return *this;} };
      MO m(1); MO n(mv::move_if_noexcept(m)); (void)n;
#else
      struct MO { int v; explicit MO(int x):v(x){} MO(MO&&o) noexcept(false):v(o.v){}
        MO& operator=(MO&&o) noexcept(false){v=o.v;return *this;}
        private: MO(const MO&); MO& operator=(const MO&); };
      MO m(1); MO n(std::move_if_noexcept(m)); (void)n;
#endif'''),

    # ---- fwd / forward ----
    ('fwd_plain_lvalue', '''#ifdef CXX14_MODE
      Widget w(1); Widget w2(mv::fwd(w)); (void)w2;
#else
      Widget w(1); Widget w2(std::forward<Widget &>(w)); (void)w2;
#endif'''),
    ('fwd_tag', '''#ifdef CXX14_MODE
      Widget w(1); Widget w2(mv::fwd(MOVE(w))); (void)w2;
#else
      Widget w(1); Widget w2(MOVE(w)); (void)w2;
#endif'''),

    # ---- swap ----
    ('swap_movable', 'Widget a(1), b(2); mv::swap(a, b);'),
    ('swap_copyonly', 'CopyOnly a(1), b(2); mv::swap(a, b);'),
    ('swap_moveonly', 'MoveOnly a(1), b(2); mv::swap(a, b);'),
    ('swap_union', 'U a, b; a.i = 1; b.i = 2; mv::swap(a, b);'),
    ('swap_arr_scalar', 'int a[2] = {1,2}, b[2] = {3,4}; mv::swap(a, b);'),
    ('swap_arr_class', 'Widget a[2] = {Widget(1), Widget(2)}; Widget b[2] = {Widget(3), Widget(4)}; mv::swap(a, b);'),
    ('swap_arr_2d', 'int a[2][2] = {{1,2},{3,4}}; int b[2][2] = {{5,6},{7,8}}; mv::swap(a, b);'),
    ('swap_scalar_rejected', 'int a = 1, b = 2; mv::swap(a, b);'),
    ('swap_pointer_rejected', 'int *a = 0, *b = 0; mv::swap(a, b);'),
    ('swap_const_rejected', 'const Widget a(1), b(2); mv::swap(a, b);'),
    ('swap_volatile_rejected', 'volatile Widget a, b; mv::swap(a, b);'),
    ('swap_arr_const_rejected', 'const int a[2] = {1,2}; const int b[2] = {3,4}; mv::swap(a, b);'),
    ('swap_nocopy_nomove_rejected', 'NoCopyNoMove a(1), b(2); mv::swap(a, b);'),
    ('swap_tagctor_copyassign', 'MoveCtorCopyAssign a(1), b(2); mv::swap(a, b);'),

    # ---- exchange ----
    ('exchange_copy_class', 'Widget a(1), b(2); Widget old = mv::exchange(a, b); (void)old;'),
    ('exchange_copyonly', 'CopyOnly a(1), b(2); CopyOnly old = mv::exchange(a, b); (void)old;'),
    ('exchange_scalar', 'int a = 1, b = 2; int old = mv::exchange(a, b); (void)old;'),
    ('exchange_self', 'Widget a(1); Widget old = mv::exchange(a, a); (void)old;'),
    ('exchange_tag_entry', '''#ifdef CXX14_MODE
      Widget a(1), b(2); mv::rvalue<Widget> old = mv::exchange(a, mv::move(b)); (void)old;
#else
      Widget a(1), b(2); Widget old = std::exchange(a, MOVE(b)); (void)old;
#endif'''),
    ('exchange_moveonly_tag_entry', '''#ifdef CXX14_MODE
      MoveOnly a(1), b(2); mv::rvalue<MoveOnly> old = mv::exchange(a, mv::move(b)); (void)old;
#else
      MoveOnly a(1), b(2); MoveOnly old = std::exchange(a, MOVE(b)); (void)old;
#endif'''),

    # ---- 新增对抗性用例（候选缺陷）----
    ('swap_explicit_tagctor_copyassign', 'ExplicitTagCopyAssign a(1), b(2); mv::swap(a, b); (void)a; (void)b;'),
    ('consume_move_plain_nocustom', 'PlainCopy p(1); PlainCopy q(MOVE(p)); (void)q;'),
    ('consume_move_union', 'U u; u.i = 1; U v(MOVE(u)); (void)v;'),
    ('exchange_array_rejected', 'int a[2] = {1,2}; int b[2] = {3,4}; (void)mv::exchange(a, b);'),
    ('exchange_tag_entry_plain', '''#ifdef CXX14_MODE
      PlainCopy a(1), b(2); mv::rvalue<PlainCopy> old = mv::exchange(a, mv::move(b)); (void)old;
#else
      PlainCopy a(1), b(2); PlainCopy old = std::exchange(a, MOVE(b)); (void)old;
#endif'''),
    ('minoe_custom_nothrow_one_copyonly', '''#ifdef CXX14_MODE
      CopyNoTag c(1); mv::tag<CopyNoTag> t = mv::move_if_noexcept(c); (void)t;
#else
      CopyNoTag c(1); const CopyNoTag &r = std::move_if_noexcept(c); (void)r;
#endif'''),
    ('exchange_explicit_tag_copyassign', 'ExplicitTagCopyAssign a(1), b(2); ExplicitTagCopyAssign old = mv::exchange(a, b); (void)old;'),
    ('swap_arr_explicit_tag_copyassign', 'ExplicitTagCopyAssign a[2] = {ExplicitTagCopyAssign(1), ExplicitTagCopyAssign(2)}; ExplicitTagCopyAssign b[2] = {ExplicitTagCopyAssign(3), ExplicitTagCopyAssign(4)}; mv::swap(a, b); (void)a; (void)b;'),
    ('swap_exception_throwing_tag', '''ThrowingTagMove a(1), b(2);
      try { mv::swap(a, b); } catch (int) { }
      (void)a; (void)b;'''),

    # ---- 新增对抗性用例（第二轮）----
    ('exchange_tag_entry_explicit_tagctor', '''#ifdef CXX14_MODE
      ExplicitTagCopyAssign a(1), b(2); mv::rvalue<ExplicitTagCopyAssign> old = mv::exchange(a, mv::move(b)); (void)old;
#else
      ExplicitTagCopyAssign a(1), b(2); ExplicitTagCopyAssign old = std::exchange(a, MOVE(b)); (void)old;
#endif'''),
    ('tag_ref_normalization', '''#ifdef CXX14_MODE
      int x = 1; mv::tag<int &> t(x); t.get() = 9;
#else
      (void)0;
#endif'''),
    ('tag_void_instantiation', '''#ifdef CXX14_MODE
      (void)sizeof(mv::tag<void>);
#else
      (void)0;
#endif'''),
    ('rvalue_overaligned', '''#ifdef CXX14_MODE
      OverAligned a; mv::rvalue<OverAligned> r(mv::move(a)); (void)r;
#else
      OverAligned a; OverAligned b(std::move(a)); (void)b;
#endif'''),

    # ---- traits ----
    ('trait_is_tag', '''#ifdef CXX14_MODE
      typedef mv::tag<Widget> T; static_assert_check(mv::is_tag<T>::value, 1);
#else
      static_assert_check(1, 1);
#endif'''),
]


def source(body):
    helper = '''
template <int A> struct Mycheck { enum { value = A }; };
template <int A, int B> struct static_assert_check { enum { ok = (Mycheck<A>::value == B) }; };
'''
    return COMMON + helper + '\nint main()\n{\n  ' + body + '\n  return 0;\n}\n'


def compile_one(args):
    idx, name, body = args
    src = source(body)
    base = os.path.join(WORK, 'case_%03d_%s' % (idx, name))
    c14 = base + '_cxx14.cpp'
    cst = base + '_std.cpp'
    with open(c14, 'w') as f:
        f.write(src)
    with open(cst, 'w') as f:
        f.write(src)
    r14 = subprocess.run(['g++', '-std=c++98', '-DCXX14_MODE',
                          '-I' + os.path.join(REPO, 'include'), '-fsyntax-only', c14],
                         capture_output=True, text=True)
    rst = subprocess.run(['g++', '-std=c++17', '-fsyntax-only', cst],
                         capture_output=True, text=True)
    return (idx, name, r14.returncode == 0, rst.returncode == 0,
            (r14.stderr or ''), (rst.stderr or ''))


def main():
    tasks = [(i, n, b) for i, (n, b) in enumerate(CASES)]
    with ThreadPoolExecutor(max_workers=8) as ex:
        results = list(ex.map(compile_one, tasks))
    mism = [r for r in results if r[2] != r[3]]
    print('cases=%d mismatch=%d' % (len(results), len(mism)))
    with open(os.path.join(WORK, 'results.txt'), 'w') as f:
        for r in results:
            f.write('%03d %-34s cxx14=%-6s std=%-6s\n'
                    % (r[0], r[1], 'OK' if r[2] else 'REJECT', 'OK' if r[3] else 'REJECT'))
    for r in mism:
        idx, name, a, b, e14, est = r
        print('\nMISMATCH #%03d %s  cxx14=%s std=%s'
              % (idx, name, 'OK' if a else 'REJECT', 'OK' if b else 'REJECT'))
        print('  cxx14: %s' % ' '.join(e14.split())[:240])
        print('  std  : %s' % ' '.join(est.split())[:240])
    return 0


if __name__ == '__main__':
    sys.exit(main())
