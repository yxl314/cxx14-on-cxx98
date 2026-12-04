// tuple swap 与比较运算符（C++98 黑盒；[tuple.swap] 20.4.2.8、[tuple.rel] 20.4.2.7）。
//
// 覆盖契约：
//   * 成员 swap / 自由 swap 0~8 元（值交换、自交换安全）；
//   * ADL 定制 swap 必须被调用（BUG-TUPLE-003）；私有拷贝赋值 + ADL swap 类型；
//   * move-only 元素（tag 三交换）swap 可用；引用元素 swap 交换被引用对象值；
//   * 六件套比较 == != < <= > >=：逐元素短路、字典序、1~8 元、嵌套元素。
#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

namespace
{

// ADL 定制 swap 类型（拷贝赋值 private；只能通过 ADL swap 换值）
struct AdlSwap
{
  int v;
  AdlSwap() : v(0) {}
  explicit AdlSwap(int x) : v(x) {}
  AdlSwap(const AdlSwap &o) : v(o.v) {}

private:
  AdlSwap &operator=(const AdlSwap &);
};

int g_adl_swap_calls = 0;

void swap(AdlSwap &a, AdlSwap &b)
{
  ++g_adl_swap_calls;
  AdlSwap t(a);
  a.v = b.v;
  b.v = t.v;
}

// 仅 tag 移动入口的 move-only 类型
struct MoveOnly
{
  int v;
  MoveOnly() : v(0) {}
  explicit MoveOnly(int x) : v(x) {}
  MoveOnly(const cxx14::tag<MoveOnly> &o) : v(o.get().v) { o.get().v = -1; }
  MoveOnly &operator=(const cxx14::tag<MoveOnly> &o)
  {
    v = o.get().v;
    o.get().v = -1;
    return *this;
  }

private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};

struct Empty
{
};

// 比较运算符抛异常的元素类型：覆盖 __tuple_compare 的 call-site EH 边
struct ThrowingCompare
{
  int v;
  ThrowingCompare() : v(0) {}
  explicit ThrowingCompare(int x) : v(x) {}
  bool operator==(const ThrowingCompare &o) const
  {
    (void)o;
    throw 7;
  }
  bool operator<(const ThrowingCompare &o) const
  {
    (void)o;
    throw 8;
  }
};

struct Point
{
  int x;
  int y;
  Point() : x(0), y(0) {}
  Point(int a, int b) : x(a), y(b) {}
  bool operator==(const Point &o) const { return x == o.x && y == o.y; }
  bool operator<(const Point &o) const
  {
    return x < o.x || (x == o.x && y < o.y);
  }
};

} // namespace

TEST(TupleSwapCompare, MemberSwapArities)
{
  // 0~8 元成员 swap
  cxx14::tuple<> t0;
  t0.swap(t0);

  cxx14::tuple<int> a1(1), b1(2);
  a1.swap(b1);
  EXPECT_EQ(2, cxx14::get<0>(a1));
  EXPECT_EQ(1, cxx14::get<0>(b1));

  cxx14::tuple<int, int> a2(1, 2), b2(3, 4);
  a2.swap(b2);
  EXPECT_EQ(3, cxx14::get<0>(a2));
  EXPECT_EQ(2, cxx14::get<1>(b2));

  cxx14::tuple<int, int, int> a3(1, 2, 3), b3(4, 5, 6);
  a3.swap(b3);
  EXPECT_EQ(6, cxx14::get<2>(a3));

  cxx14::tuple<int, int, int, int> a4(1, 2, 3, 4), b4(5, 6, 7, 8);
  a4.swap(b4);
  EXPECT_EQ(8, cxx14::get<3>(a4));

  cxx14::tuple<int, int, int, int, int> a5(1, 2, 3, 4, 5);
  cxx14::tuple<int, int, int, int, int> b5(6, 7, 8, 9, 10);
  a5.swap(b5);
  EXPECT_EQ(10, cxx14::get<4>(a5));

  cxx14::tuple<int, int, int, int, int, int> a6(1, 2, 3, 4, 5, 6);
  cxx14::tuple<int, int, int, int, int, int> b6(7, 8, 9, 10, 11, 12);
  a6.swap(b6);
  EXPECT_EQ(12, cxx14::get<5>(a6));

  cxx14::tuple<int, int, int, int, int, int, int> a7(1, 2, 3, 4, 5, 6, 7);
  cxx14::tuple<int, int, int, int, int, int, int> b7(8, 9, 10, 11, 12, 13, 14);
  a7.swap(b7);
  EXPECT_EQ(14, cxx14::get<6>(a7));

  cxx14::tuple<int, int, int, int, int, int, int, int> a8(1, 2, 3, 4, 5, 6, 7,
                                                          8);
  cxx14::tuple<int, int, int, int, int, int, int, int> b8(9, 10, 11, 12, 13, 14,
                                                          15, 16);
  a8.swap(b8);
  EXPECT_EQ(16, cxx14::get<7>(a8));

  // 自交换（内建元素）安全
  a2.swap(a2);
  EXPECT_EQ(3, cxx14::get<0>(a2));
}

TEST(TupleSwapCompare, FreeSwapArities)
{
  cxx14::tuple<int, double> a(1, 2.5), b(3, 4.5);
  cxx14::swap(a, b);
  EXPECT_EQ(3, cxx14::get<0>(a));
  EXPECT_EQ(4.5, cxx14::get<1>(a));
  EXPECT_EQ(1, cxx14::get<0>(b));

  cxx14::tuple<int, int, int> c(1, 2, 3), d(4, 5, 6);
  cxx14::swap(c, d);
  EXPECT_EQ(6, cxx14::get<2>(c));

  cxx14::tuple<int, int, int, int, int, int, int, int> e(1, 2, 3, 4, 5, 6, 7,
                                                          8);
  cxx14::tuple<int, int, int, int, int, int, int, int> f(9, 10, 11, 12, 13, 14,
                                                          15, 16);
  cxx14::swap(e, f);
  EXPECT_EQ(16, cxx14::get<7>(e));
}

TEST(TupleSwapCompare, AdlCustomSwap)
{
  // BUG-TUPLE-003：ADL 定制 swap 必须被调用
  AdlSwap s1(1), s2(2);
  cxx14::tuple<AdlSwap, AdlSwap> a(s1, s2);
  cxx14::tuple<AdlSwap, AdlSwap> b(AdlSwap(3), AdlSwap(4));
  g_adl_swap_calls = 0;
  a.swap(b);
  EXPECT_EQ(2, g_adl_swap_calls);
  EXPECT_EQ(3, cxx14::get<0>(a).v);
  EXPECT_EQ(4, cxx14::get<1>(a).v);
  EXPECT_EQ(1, cxx14::get<0>(b).v);
  EXPECT_EQ(2, cxx14::get<1>(b).v);

  // 自由 swap 同样走 ADL
  g_adl_swap_calls = 0;
  cxx14::swap(a, b);
  EXPECT_EQ(2, g_adl_swap_calls);

  // move-only 元素（tag 三交换）
  MoveOnly m1(11), m2(22);
  cxx14::tuple<MoveOnly> c(cxx14::move(m1));
  cxx14::tuple<MoveOnly> d(cxx14::move(m2));
  c.swap(d);
  EXPECT_EQ(22, cxx14::get<0>(c).v);
  EXPECT_EQ(11, cxx14::get<0>(d).v);
  cxx14::swap(c, d);
  EXPECT_EQ(11, cxx14::get<0>(c).v);
}

TEST(TupleSwapCompare, ReferenceElementSwap)
{
  // 引用元素 swap：交换被引用对象的值（引用本身不可重绑）
  int x = 1, y = 2;
  cxx14::tuple<int &, int &> ra(x, y), rb(y, x);
  cxx14::swap(ra, rb);
  EXPECT_EQ(1, x);
  EXPECT_EQ(2, y);

  cxx14::tuple<int &> r1(x);
  cxx14::tuple<int &> r2(y);
  r1.swap(r2);
  EXPECT_EQ(2, x);
  EXPECT_EQ(1, y);

  // const 引用元素 swap 不要求可写 referent（只交换引用？C++ 不能重绑）
  // 本库对 const T& 元素 swap 会替换 referent 的地址？—— 引用元素 swap 走
  // tuple_swap_one：对引用类型即交换 referent 值（const referent 不可写 →
  // 该组合不提供，矩阵记录）。此处不实例化。
}

TEST(TupleSwapCompare, ComparisonOperators)
{
  // 1 元
  cxx14::tuple<int> a1(1), b1(2), a1copy(a1);
  EXPECT_TRUE(a1 == a1copy);
  EXPECT_TRUE(a1 != b1);
  EXPECT_TRUE(a1 < b1);
  EXPECT_TRUE(a1 <= b1);
  EXPECT_TRUE(b1 > a1);
  EXPECT_TRUE(b1 >= a1);

  // 2~8 元字典序
  cxx14::tuple<int, int> a2(1, 2), b2(1, 3), c2(1, 2);
  EXPECT_TRUE(a2 == c2);
  EXPECT_TRUE(a2 != b2);
  EXPECT_TRUE(a2 < b2);
  EXPECT_TRUE(a2 <= b2);
  EXPECT_TRUE(b2 > a2);
  EXPECT_TRUE(b2 >= a2);

  cxx14::tuple<int, int, int> a3(1, 2, 3), b3(1, 2, 4);
  EXPECT_TRUE(a3 < b3);

  cxx14::tuple<int, int, int, int> a4(1, 2, 3, 4), b4(1, 2, 3, 5);
  EXPECT_TRUE(a4 < b4);

  cxx14::tuple<int, int, int, int, int> a5(1, 2, 3, 4, 5);
  cxx14::tuple<int, int, int, int, int> b5(1, 2, 3, 4, 6);
  EXPECT_TRUE(a5 < b5);

  cxx14::tuple<int, int, int, int, int, int> a6(1, 2, 3, 4, 5, 6);
  cxx14::tuple<int, int, int, int, int, int> b6(1, 2, 3, 4, 5, 7);
  EXPECT_TRUE(a6 < b6);

  cxx14::tuple<int, int, int, int, int, int, int> a7(1, 2, 3, 4, 5, 6, 7);
  cxx14::tuple<int, int, int, int, int, int, int> b7(1, 2, 3, 4, 5, 6, 8);
  EXPECT_TRUE(a7 < b7);

  cxx14::tuple<int, int, int, int, int, int, int, int> a8(1, 2, 3, 4, 5, 6, 7,
                                                          8);
  cxx14::tuple<int, int, int, int, int, int, int, int> b8(1, 2, 3, 4, 5, 6, 7,
                                                          9);
  EXPECT_TRUE(a8 < b8);

  // 0 元比较
  cxx14::tuple<> e0, e1;
  EXPECT_TRUE(e0 == e1);
  EXPECT_FALSE(e0 != e1);
  EXPECT_FALSE(e0 < e1);
  EXPECT_TRUE(e0 <= e1);

  // 嵌套自定义类型（operator< / operator==）
  cxx14::tuple<int, Point> p1(1, Point(1, 2));
  cxx14::tuple<int, Point> p2(1, Point(1, 3));
  EXPECT_TRUE(p1 < p2);
  EXPECT_TRUE(p1 != p2);
  EXPECT_TRUE(p2 > p1);

  // 短路语义：第 0 个元素已决定顺序时不再比较后续
  cxx14::tuple<int, int> s1(1, 100), s2(2, 0);
  EXPECT_TRUE(s1 < s2);
  EXPECT_FALSE(s2 < s1);
  EXPECT_FALSE(s1 == s2);
  EXPECT_TRUE(s1 != s2);

  // 元素已相等时继续比较后续元素（&& 右侧、|| 右侧被求值）
  cxx14::tuple<int, int> eq1(1, 2), eq2(1, 3);
  EXPECT_FALSE(eq1 == eq2);
  EXPECT_TRUE(eq2 != eq1);
  EXPECT_TRUE(eq1 <= eq2);
  EXPECT_TRUE(eq2 >= eq1);

  // call-site EH 边：元素比较抛异常时正确透传（只触及异常清理边，不吞异常）
  cxx14::tuple<ThrowingCompare> tc1, tc2;
  EXPECT_THROW((void)(tc1 == tc2), int);
  EXPECT_THROW((void)(tc1 < tc2), int);
  cxx14::tuple<ThrowingCompare, ThrowingCompare> td1, td2;
  EXPECT_THROW((void)(td1 == td2), int);
  EXPECT_THROW((void)(td2 < td1), int);
}

// A-005 回归：异元数 tuple 不可比较（SFINAE 拒绝）——正向侧只能锁“同元数仍可用”；
// 编译期拒绝由负向用例 neg_compare_arity_mismatch.cpp 锁定。
TEST(TupleSwapCompare, HeterogeneousSameArityComparison)
{
  // 异构元素类型、同元数：6 算子全部可用且语义按元素比较（A-007 回归，
  // 修复前 > / <= 因 __tuple_compare 实参-模板实参反向而硬错）
  cxx14::tuple<int> a1(1), b1(2);
  cxx14::tuple<long> c1(1L), d1(2L);
  EXPECT_TRUE(a1 == c1);
  EXPECT_FALSE(a1 != c1);
  EXPECT_TRUE(a1 < d1);
  EXPECT_TRUE(d1 > a1);
  EXPECT_TRUE(a1 <= c1);
  EXPECT_TRUE(a1 <= d1);
  EXPECT_TRUE(c1 >= a1);
  EXPECT_FALSE(a1 > d1);
  EXPECT_FALSE(d1 <= a1);
  EXPECT_TRUE(b1 == d1);
  EXPECT_TRUE(c1 < b1);
  EXPECT_TRUE(b1 > c1);

  // 多元素混合元素类型（int/char vs long/char），字典序 + 6 算子
  cxx14::tuple<int, char> m1(1, 'a');
  cxx14::tuple<long, char> m2(1L, 'b');
  cxx14::tuple<long, char> m3(2L, 'a');
  EXPECT_FALSE(m1 == m2);
  EXPECT_TRUE(m1 != m2);
  EXPECT_TRUE(m1 < m2);
  EXPECT_TRUE(m2 > m1);
  EXPECT_TRUE(m1 <= m2);
  EXPECT_TRUE(m2 >= m1);
  EXPECT_TRUE(m1 < m3);
  EXPECT_TRUE(m3 > m1);
  EXPECT_FALSE(m1 >= m3);
  EXPECT_TRUE(m1 <= m3);

  // const 异构元素
  const cxx14::tuple<int> ca(1);
  const cxx14::tuple<long> cl(2L);
  EXPECT_TRUE(ca < cl);
  EXPECT_TRUE(cl > ca);
  EXPECT_TRUE(ca <= cl);
  EXPECT_TRUE(cl >= ca);
  EXPECT_FALSE(ca == cl);
  EXPECT_TRUE(ca != cl);

  // 引用成员 vs 值成员（同元数、异构元素）
  int x = 5;
  cxx14::tuple<int &> rx(x);
  cxx14::tuple<long> lv(5L);
  EXPECT_TRUE(rx == lv);
  EXPECT_TRUE(rx <= lv);
  EXPECT_TRUE(rx >= lv);
  EXPECT_FALSE(rx < lv);
  EXPECT_FALSE(rx > lv);
  x = 6;
  EXPECT_TRUE(rx > lv);
  EXPECT_TRUE(rx >= lv);
  EXPECT_TRUE(lv < rx);
}
