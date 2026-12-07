// ===========================================================================
// src/tests/unit/utility/utility_bug_pair_nested_ref_swap_test.cpp
//
// 【缺陷回归】R2-UTILITY-001（P1）：pair 的嵌套含引用元素 swap 静默丢值。
//
// 最小复现（Round-2 狩猎 + lead 独立复现）：
//   int a=1,b=2,c=3,d=4;
//   typedef pair<int&,int&> Inner; typedef pair<Inner,int> Outer;
//   Inner ia(a,b), ib(c,d); Outer x(ia,10), y(ib,20); x.swap(y);
//   cxx14: a=3 b=4 c=3 d=4（c/d 没交换，第二组 referent 被写成第一组新值）
//   std  : a=3 b=4 c=1 d=2
//
// 根因：旧 pair::swap 用"去引用类型的三拷贝"：_T1 = pair<int&,int&> 本身
// 不是引用，`_V1 __tmp1 = first` 的拷贝临时量绑定同一组引用（别名），
// 第二步赋值读到已改写对象 → 丢值。
// 修复：pair::swap 改为逐元素分派 detail::__pair_swap_one（有成员 swap →
// a.swap(b) 递归；tag 可移动 → move_detail::swap_one；其余 → std::swap），
// 与 std::pair::swap 的逐元素 swap 语义一致，同时让 move-only 元素可 swap。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -Werror
//           -I src/include src/tests/unit/utility/utility_bug_pair_nested_ref_swap_test.cpp -o /tmp/t
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

TEST(UtilityBugPairNestedRefSwap, NestedPairOfReferencesSwapsReferents)
{
  int a = 1;
  int b = 2;
  int c = 3;
  int d = 4;
  typedef cxx14::pair<int&, int&> Inner;
  typedef cxx14::pair<Inner, int> Outer;
  Inner ia(a, b);
  Inner ib(c, d);
  Outer x(ia, 10);
  Outer y(ib, 20);

  x.swap(y);

  EXPECT_EQ(3, a);
  EXPECT_EQ(4, b);
  EXPECT_EQ(1, c);
  EXPECT_EQ(2, d);
  EXPECT_EQ(20, x.second);
  EXPECT_EQ(10, y.second);
}

TEST(UtilityBugPairNestedRefSwap, MixedNestedPairRefAndValue)
{
  int a = 1;
  int c = 3;
  typedef cxx14::pair<int&, int> Inner;
  typedef cxx14::pair<Inner, int> Outer;
  Inner ia(a, 5);
  Inner ib(c, 6);
  Outer x(ia, 10);
  Outer y(ib, 20);

  x.swap(y);

  EXPECT_EQ(3, a);
  EXPECT_EQ(1, c);
  EXPECT_EQ(6, x.first.second);
  EXPECT_EQ(5, y.first.second);
}

TEST(UtilityBugPairNestedRefSwap, FreeSwapSameSemantics)
{
  int a = 1;
  int b = 2;
  typedef cxx14::pair<int&, int&> Inner;
  typedef cxx14::pair<Inner, int> Outer;
  Inner ia(a, b);
  Inner ib(a, b);
  Outer x(ia, 1);
  Outer y(ib, 2);

  cxx14::swap(x, y);

  EXPECT_EQ(2, x.second);
  EXPECT_EQ(1, y.second);
}

// move-only 元素（unique_ptr）的 pair::swap 可用（旧实现三拷贝硬错）。
TEST(UtilityBugPairNestedRefSwap, MoveOnlyElementCanSwap)
{
  cxx14::unique_ptr<int> p(new int(5));
  cxx14::unique_ptr<int> q(new int(6));
  cxx14::pair<cxx14::unique_ptr<int>, int> x(cxx14::move(p), 1);
  cxx14::pair<cxx14::unique_ptr<int>, int> y(cxx14::move(q), 2);

  x.swap(y);

  EXPECT_EQ(6, *x.first);
  EXPECT_EQ(2, x.second);
  EXPECT_EQ(5, *y.first);
  EXPECT_EQ(1, y.second);
}

// 普通值 pair 交换不变。
TEST(UtilityBugPairNestedRefSwap, PlainPairStillSwaps)
{
  cxx14::pair<int, int> x(1, 2);
  cxx14::pair<int, int> y(3, 4);

  x.swap(y);

  EXPECT_EQ(3, x.first);
  EXPECT_EQ(4, x.second);
  EXPECT_EQ(1, y.first);
  EXPECT_EQ(2, y.second);
}
