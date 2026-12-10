// pair 嵌套含引用元素 swap 回归：pair<int&,int&> 作为元素时必须逐元素交换（去引用
// 类型的三拷贝会让临时量绑定同一组引用（别名），第二步赋值丢值）。pair::swap 走逐元素
// 分派：有成员 swap → 递归、tag 可移动 → swap_one、其余 → std::swap，move-only 元素
// 也可 swap；与 std::pair::swap 语义一致。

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

// move-only 元素（unique_ptr）的 pair::swap 可用。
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
