// ===========================================================================
// src/tests/unit/functional/bind_tag_arity_test.cpp
//
// 契约簇：cxx14::bind 的 `tag<_Func>` 形参族（0~8 个绑定实参，共 9 个重载）。
// 标准依据：C++14 [func.bind] p1-3 的 `bind(F&& f, BoundArgs&&... args)` 以
//   move/decay-copy 保存可调用体的 C++98 等价入口（A-R4-COMPOSITE-001 修复）。
// 目的：实例化并**实际执行** bind(const tag<_Func>&, b0..bN) 的全部 9 个重载
//   （N=0..8），使新增 tag 重载的函数体/闭括号行与 `_Bind(const tag<_Functor>&,
//   ...)` 构造族进入覆盖率统计；并验证 direct-init 载体消费后的调用结果。
// 黑盒：只 include 模块聚合头；0~2 元档复用 oracle/functional_test_util.hpp 的
//   fun0..fun2（带 result_type，返回值为各实参加权，便于校验实参个数/顺序）；
//   3~8 元档使用本文件定义的 move-only 非平凡析构可调用体（同时验证 tag 就地
//   移动语义，并让高元数档的清理路径归属到正常返回）。
// 边界：tag 形参族返回 `rvalue<_Bind<...>>` 载体（C++98 无移动构造），调用点
//   按既有约定 direct-init 消费，见 docs/test-contract/functional.md §2 差异 #12。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include "functional_test_util.hpp"

namespace
{

// tag 形参族的 9 个绑定实参数（0..8）对应的 binder 类型。
typedef cxx14::_Bind<fntest::fun0()> bind0_type;
typedef cxx14::_Bind<fntest::fun1(int)> bind1_type;
typedef cxx14::_Bind<fntest::fun2(int, int)> bind2_type;

// 3..8 元档改用“非平凡析构 + tag 移动构造”的 move-only 可调用体：既验证高元数
// 档的 tag 就地移动语义，又让这些 tag 重载走“存在局部清理对象”的实例化形态
// （-O0 --coverage 下闭括号清理行才会被归属到正常返回路径；纯平凡可调用体的
// 同名实例化只有 EH 合成块，会产生无法执行的记帐行）。
struct move_only_multiarity
{
  typedef int result_type;
  int v;

  explicit move_only_multiarity(int __v) : v(__v) {}
  ~move_only_multiarity() {}

  move_only_multiarity(const cxx14::tag<move_only_multiarity> &__o)
      : v(__o.get().v)
  {
    __o.get().v = -1;
  }

  int operator()(int __a1, int __a2, int __a3) const
  {
    return __a1 * 100 + __a2 * 10 + __a3;
  }
  int operator()(int __a1, int __a2, int __a3, int __a4) const
  {
    return __a1 * 1000 + __a2 * 100 + __a3 * 10 + __a4;
  }
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5) const
  {
    return __a1 + __a2 * 2 + __a3 * 3 + __a4 * 4 + __a5 * 5;
  }
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5,
                 int __a6) const
  {
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + 6;
  }
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
                 int __a7) const
  {
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + 7;
  }
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
                 int __a7, int __a8) const
  {
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + __a8 + 8;
  }

private:
  move_only_multiarity(const move_only_multiarity &);
  move_only_multiarity &operator=(const move_only_multiarity &);
};

typedef cxx14::_Bind<move_only_multiarity(int, int, int)> bind3_mo_type;
typedef cxx14::_Bind<move_only_multiarity(int, int, int, int)> bind4_mo_type;
typedef cxx14::_Bind<move_only_multiarity(int, int, int, int, int)>
    bind5_mo_type;
typedef cxx14::_Bind<move_only_multiarity(int, int, int, int, int, int)>
    bind6_mo_type;
typedef cxx14::_Bind<move_only_multiarity(int, int, int, int, int, int, int)>
    bind7_mo_type;
typedef cxx14::_Bind<
    move_only_multiarity(int, int, int, int, int, int, int, int)>
    bind8_mo_type;

} // namespace

// ---------------------------------------------------------------------------
// N = 0..2：bind(const tag<_Func>& [, b0, b1])
// ---------------------------------------------------------------------------
TEST(FunctionalBindTagArity, TagOverloadZeroToTwoBoundArgs)
{
  // N=0：fun0()，无绑定实参
  {
    fntest::fun0 __f;
    bind0_type __b(cxx14::bind(cxx14::move(__f)));
    EXPECT_EQ(100, __b());
  }

  // N=1：fun1(1) = 1 + 1
  {
    fntest::fun1 __f;
    bind1_type __b(cxx14::bind(cxx14::move(__f), 1));
    EXPECT_EQ(2, __b());
  }

  // N=2：fun2(1, 2) = 1 * 10 + 2
  {
    fntest::fun2 __f;
    bind2_type __b(cxx14::bind(cxx14::move(__f), 1, 2));
    EXPECT_EQ(12, __b());
  }
}

// ---------------------------------------------------------------------------
// N = 3..5：bind(const tag<_Func>&, b0, b1, ..., b(N-1))
// ---------------------------------------------------------------------------
TEST(FunctionalBindTagArity, TagOverloadThreeToFiveBoundArgs)
{
  // N=3：f(1, 2, 3) = 123
  {
    move_only_multiarity __f(0);
    bind3_mo_type __b(cxx14::bind(cxx14::move(__f), 1, 2, 3));
    EXPECT_EQ(-1, __f.v); // tag 就地移动
    EXPECT_EQ(123, __b());
  }

  // N=4：f(1, 2, 3, 4) = 1234
  {
    move_only_multiarity __f(0);
    bind4_mo_type __b(cxx14::bind(cxx14::move(__f), 1, 2, 3, 4));
    EXPECT_EQ(1234, __b());
  }

  // N=5：f(1..5) = 1 + 2*2 + 3*3 + 4*4 + 5*5 = 55
  {
    move_only_multiarity __f(0);
    bind5_mo_type __b(cxx14::bind(cxx14::move(__f), 1, 2, 3, 4, 5));
    EXPECT_EQ(55, __b());
  }
}

// ---------------------------------------------------------------------------
// N = 6..8：bind(const tag<_Func>&, b0, b1, ..., b(N-1))（定长上限档）
// ---------------------------------------------------------------------------
TEST(FunctionalBindTagArity, TagOverloadSixToEightBoundArgs)
{
  // N=6：f(1..6) = 1+2+3+4+5+6 + 6 = 27
  {
    move_only_multiarity __f(0);
    bind6_mo_type __b(cxx14::bind(cxx14::move(__f), 1, 2, 3, 4, 5, 6));
    EXPECT_EQ(27, __b());
  }

  // N=7：f(1..7) = 28 + 7 = 35
  {
    move_only_multiarity __f(0);
    bind7_mo_type __b(cxx14::bind(cxx14::move(__f), 1, 2, 3, 4, 5, 6, 7));
    EXPECT_EQ(35, __b());
  }

  // N=8：f(1..8) = 36 + 8 = 44（定型上限 8 个绑定实参）
  {
    move_only_multiarity __f(0);
    bind8_mo_type __b(
        cxx14::bind(cxx14::move(__f), 1, 2, 3, 4, 5, 6, 7, 8));
    EXPECT_EQ(44, __b());
  }
}

// ---------------------------------------------------------------------------
// 8 元档 + move-only 可调用体：tag 形参把可调用体**就地移动**进 binder（源对象
// 进入 moved-from 状态，v 置 -1），并实际执行 8 元 tag 重载的返回/清理路径。
// ---------------------------------------------------------------------------
namespace
{
struct move_only_fun8
{
  typedef int result_type;
  int v;

  explicit move_only_fun8(int __v) : v(__v) {}
  move_only_fun8(const cxx14::tag<move_only_fun8> &__o) : v(__o.get().v)
  {
    __o.get().v = -1;
  }
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
                 int __a7, int __a8) const
  {
    return v + __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + __a8;
  }

private:
  move_only_fun8(const move_only_fun8 &);
  move_only_fun8 &operator=(const move_only_fun8 &);
};
typedef cxx14::_Bind<move_only_fun8(int, int, int, int, int, int, int, int)>
    bind8_move_only_type;
} // namespace

TEST(FunctionalBindTagArity, TagOverloadMovesFunctorAtMaxArity)
{
  move_only_fun8 __f(1);
  bind8_move_only_type __b(
      cxx14::bind(cxx14::move(__f), 1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_EQ(-1, __f.v); // 源可调用体已被移走（tag 移动构造置 -1）
  EXPECT_EQ(37, __b());  // 1 + (1+2+...+8) = 37
}
