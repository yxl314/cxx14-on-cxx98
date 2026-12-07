// ===========================================================================
// src/tests/unit/tuple/tuple_bug_nested_ref_swap_test.cpp
//
// 【缺陷回归】R2-TUPLE-001：嵌套 tuple 含引用元素时，swap 丢失被引用值。
//
// 最小复现（Round-2 狩猎 + lead 独立复现）：
//   int a=1,b=2;
//   tuple<tuple<int&> > t((tuple<int&>(a))), u((tuple<int&>(b)));
//   t.swap(u);   // cxx14: a=2 b=2（错）；std: a=2 b=1（对）
//
// 根因：_Tuple_impl::_M_swap 用 tuple_swap_one 交换单元素；原分派对"有 tag
// 移动构造"的元素一律用 tag 三交换（tmp=move(a); a=move(b); b=move(tmp)）。
// 当元素本身是 tuple<int&> 时，tag 赋值是"写穿引用"，第二次赋值把 b 的
// referent 也写成 a 的新值 → 两个 referent 变成同一值（数据丢失）。
// std/GCC std::tuple 的 _M_swap 用 `using std::swap; swap(head1,head2)`，
// 对嵌套 tuple 命中 tuple 的 swap → 逐元素（最终对 int& 做值互换）。
//
// 修复：tuple_swap_impl 增加"有成员 swap"分支并优先于 tag 三交换
// （本库 tuple 自身与 unique_ptr 等都有成员 swap；member swap 与 std 的
// ADL swap 在本库类型上语义等价）。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -Werror
//           -I src/include src/tests/unit/tuple/tuple_bug_nested_ref_swap_test.cpp -o /tmp/t
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

TEST(TupleBugNestedRefSwap, TwoLevelNestedRefSwapsReferents)
{
  int a = 1;
  int b = 2;
  cxx14::tuple<int&> ta(a);
  cxx14::tuple<int&> tb(b);
  cxx14::tuple<cxx14::tuple<int&> > t(ta);
  cxx14::tuple<cxx14::tuple<int&> > u(tb);

  t.swap(u);

  EXPECT_EQ(2, a);
  EXPECT_EQ(1, b);
}

TEST(TupleBugNestedRefSwap, MixedNestedTupleRefAndValue)
{
  int x = 10;
  int y = 20;
  cxx14::tuple<int&, int> tx(x, 1);
  cxx14::tuple<int&, int> ty(y, 2);
  cxx14::tuple<cxx14::tuple<int&, int> > t(tx);
  cxx14::tuple<cxx14::tuple<int&, int> > u(ty);

  t.swap(u);

  EXPECT_EQ(20, x);
  EXPECT_EQ(10, y);
  EXPECT_EQ(2, cxx14::get<1>(cxx14::get<0>(t)));
  EXPECT_EQ(1, cxx14::get<1>(cxx14::get<0>(u)));
}

TEST(TupleBugNestedRefSwap, ThreeLevelNestedRef)
{
  int x = 1;
  int y = 2;
  typedef cxx14::tuple<int&> T1;
  typedef cxx14::tuple<T1> T2;
  typedef cxx14::tuple<T2> T3;
  T1 x1(x);
  T1 y1(y);
  T2 t2(x1);
  T2 u2(y1);
  T3 t3(t2);
  T3 u3(u2);

  t3.swap(u3);

  EXPECT_EQ(2, x);
  EXPECT_EQ(1, y);
}

// 成员 swap 路径不破坏 move-only 元素（unique_ptr）的交换。
TEST(TupleBugNestedRefSwap, UniquePtrElementStillSwaps)
{
  cxx14::unique_ptr<int> p(new int(5));
  cxx14::unique_ptr<int> q(new int(6));
  cxx14::tuple<cxx14::unique_ptr<int> > t(cxx14::move(p));
  cxx14::tuple<cxx14::unique_ptr<int> > u(cxx14::move(q));

  t.swap(u);

  EXPECT_EQ(6, *cxx14::get<0>(t));
  EXPECT_EQ(5, *cxx14::get<0>(u));
}

// 普通值 tuple 交换保持不变。
TEST(TupleBugNestedRefSwap, PlainValueTupleSwaps)
{
  cxx14::tuple<int, int> t(1, 2);
  cxx14::tuple<int, int> u(3, 4);

  t.swap(u);

  EXPECT_EQ(3, cxx14::get<0>(t));
  EXPECT_EQ(4, cxx14::get<1>(t));
  EXPECT_EQ(1, cxx14::get<0>(u));
  EXPECT_EQ(2, cxx14::get<1>(u));
}
