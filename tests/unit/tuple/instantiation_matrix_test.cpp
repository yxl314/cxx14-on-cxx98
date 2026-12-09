/* ===========================================================================
 * tuple 实例化矩阵（v8.3.1；真实项目 findings.md B9 的测试侧固化）。
 *
 * 矩阵维度：
 *   元数：1 / 2 / 3 / 4 元素（C++98 定长 8 形参实现）
 *   类型：整型 / 枚举 / 指针 / const / 函数指针 / 用户类 / 引用元素
 *   设施：make_tuple（decay）/ tie / forward_as_tuple / tuple_cat / ignore /
 *         tuple_size / tuple_element / get（索引 + 按类型）/ 成员 swap
 *   异常路径：元素拷贝抛异常时已构造元素被销毁（无泄漏、源不变）
 * =========================================================================== */

#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>
#include <string>

namespace
{

enum Color { cxx14_tuple_red = 1, cxx14_tuple_blue = 2 };

struct Widget
{
  int v;
  Widget() : v(0) { }
  explicit Widget(int x) : v(x) { }
  bool operator<(const Widget& o) const { return v < o.v; }
};

struct ThrowingCopy
{
  int v;
  static int live;
  static int copies;
  static int throw_after;
  ThrowingCopy() : v(0) { ++live; }
  explicit ThrowingCopy(int x) : v(x) { ++live; }
  ThrowingCopy(const ThrowingCopy& o) : v(o.v)
  {
    if (throw_after > 0 && copies >= throw_after)
      throw std::bad_alloc();
    ++copies;
    ++live;
  }
  ThrowingCopy& operator=(const ThrowingCopy& o) { v = o.v; return *this; }
  ~ThrowingCopy() { --live; }
  static void reset(int after) { live = 0; copies = 0; throw_after = after; }
};
int ThrowingCopy::live = 0;
int ThrowingCopy::copies = 0;
int ThrowingCopy::throw_after = 0;

typedef cxx14::tuple<int> T1;
typedef cxx14::tuple<int, double> T2;
typedef cxx14::tuple<Color, int*, Widget> T3;
typedef cxx14::tuple<Widget, int&, const int&> T3Ref;
typedef cxx14::tuple<int, double, Color, Widget> T4;

#define CXX14_MATRIX_CAT_(a, b) a##b
#define CXX14_MATRIX_CAT(a, b) CXX14_MATRIX_CAT_(a, b)
#define CXX14_MATRIX_SAME(A, B) \
  typedef char CXX14_MATRIX_CAT(cxx14_tmatrix_same_, __LINE__)[ \
      (cxx14::is_same<A, B>::value) ? 1 : -1]
#define CXX14_MATRIX_CHECK(Cond) \
  typedef char CXX14_MATRIX_CAT(cxx14_tmatrix_check_, __LINE__)[(Cond) ? 1 : -1]

typedef cxx14::tuple_element<0, T1>::type E0T1;
typedef cxx14::tuple_element<0, T2>::type E0T2;
typedef cxx14::tuple_element<1, T2>::type E1T2;
typedef cxx14::tuple_element<0, T3>::type E0T3;
typedef cxx14::tuple_element<1, T3>::type E1T3;
typedef cxx14::tuple_element<2, T3>::type E2T3;
typedef cxx14::tuple_element<0, T3Ref>::type E0T3Ref;
typedef cxx14::tuple_element<1, T3Ref>::type E1T3Ref;
typedef cxx14::tuple_element<2, T3Ref>::type E2T3Ref;
CXX14_MATRIX_SAME(E0T1, int);
CXX14_MATRIX_SAME(E0T2, int);
CXX14_MATRIX_SAME(E1T2, double);
CXX14_MATRIX_SAME(E0T3, Color);
CXX14_MATRIX_SAME(E1T3, int*);
CXX14_MATRIX_SAME(E2T3, Widget);
CXX14_MATRIX_SAME(E0T3Ref, Widget);
CXX14_MATRIX_SAME(E1T3Ref, int&);
CXX14_MATRIX_SAME(E2T3Ref, const int&);
CXX14_MATRIX_CHECK(cxx14::tuple_size<T1>::value == 1);
CXX14_MATRIX_CHECK(cxx14::tuple_size<T2>::value == 2);
CXX14_MATRIX_CHECK(cxx14::tuple_size<T3>::value == 3);
CXX14_MATRIX_CHECK(cxx14::tuple_size<T4>::value == 4);
CXX14_MATRIX_CHECK(cxx14::tuple_size<T2>::value == 2);

typedef int& (*GetIntRefFn)(T2&);
typedef const int& (*GetConstIntRefFn)(const T2&);
typedef cxx14::pair<int, double> PairID;
typedef cxx14::tuple<int, int> MakeTupleResult;
typedef cxx14::tuple<int, int> TupleCatResult;

} // namespace

TEST(TupleInstantiationMatrix, ArityAndElementTypes)
{
  GetIntRefFn gf = &cxx14::get<0>;
  GetConstIntRefFn gcf = &cxx14::get<0>;
  T2 t(3, 4.5);
  EXPECT_EQ(3, gf(t));
  EXPECT_EQ(3, gcf(t));
  gf(t) = 8;
  EXPECT_EQ(8, cxx14::get<0>(t));

  T1 t1(7);
  EXPECT_EQ(7, cxx14::get<0>(t1));

  T3 t3;
  cxx14::get<0>(t3) = cxx14_tuple_blue;
  EXPECT_EQ(cxx14_tuple_blue, cxx14::get<0>(t3));
  cxx14::get<2>(t3) = Widget(11);
  EXPECT_EQ(11, cxx14::get<2>(t3).v);

  int ref_target = 5;
  const int cref_target = 6;
  T3Ref t3r(Widget(2), ref_target, cref_target);
  EXPECT_EQ(2, cxx14::get<0>(t3r).v);
  EXPECT_EQ(5, cxx14::get<1>(t3r));   // 引用元素读取
  cxx14::get<1>(t3r) = 9;            // 经引用写穿
  EXPECT_EQ(9, ref_target);
}

TEST(TupleInstantiationMatrix, MakeTupleTieForwardAsTuple)
{
  MakeTupleResult mt = cxx14::make_tuple(1, 2);
  EXPECT_EQ(1, cxx14::get<0>(mt));
  EXPECT_EQ(2, cxx14::get<1>(mt));

  int a = 0;
  double b = 0.0;
  cxx14::tie(a, b) = cxx14::make_tuple(3, 4.5);
  EXPECT_EQ(3, a);
  EXPECT_EQ(4.5, b);

  int x = 10;
  double y = 20.5;
  cxx14::tuple<int&, double&> tr = cxx14::forward_as_tuple(x, y);
  cxx14::get<0>(tr) = 11;
  EXPECT_EQ(11, x);

  int ignored = 0;
  cxx14::tie(ignored, cxx14::ignore) = cxx14::make_tuple(5, 6);
  EXPECT_EQ(5, ignored);

  TupleCatResult cat = cxx14::tuple_cat(cxx14::make_tuple(1),
                                        cxx14::make_tuple(2));
  EXPECT_EQ(1, cxx14::get<0>(cat));
  EXPECT_EQ(2, cxx14::get<1>(cat));
}

TEST(TupleInstantiationMatrix, CopySwapAndTagMove)
{
  T2 a(1, 2.5);
  T2 b(3, 4.5);
  a.swap(b);
  EXPECT_EQ(3, cxx14::get<0>(a));
  EXPECT_EQ(2.5, cxx14::get<1>(b));
  cxx14::swap(a, b);
  EXPECT_EQ(1, cxx14::get<0>(a));

  T3 src;
  cxx14::get<2>(src) = Widget(12);
  T3 dst(cxx14::move(src)); // tag 移动构造（C++14 pair(pair&&) 载体形态）
  EXPECT_EQ(12, cxx14::get<2>(dst).v);

  T3 copied(dst);
  EXPECT_EQ(12, cxx14::get<2>(copied).v);
}

TEST(TupleInstantiationMatrix, ExceptionCleanupOnCopy)
{
  ThrowingCopy::reset(0);
  {
    cxx14::tuple<ThrowingCopy, ThrowingCopy> src(ThrowingCopy(1),
                                                 ThrowingCopy(2));
    const int live_before = ThrowingCopy::live;
    ThrowingCopy::throw_after = 1; // 允许第 1 次拷贝，第 2 次抛
    bool threw = false;
    try
    {
      cxx14::tuple<ThrowingCopy, ThrowingCopy> dst(src);
      (void)dst;
    }
    catch (const std::bad_alloc&)
    {
      threw = true;
    }
    ThrowingCopy::throw_after = 0;
    EXPECT_TRUE(threw);
    EXPECT_EQ(live_before, ThrowingCopy::live); // 部分构造已销毁，无泄漏
    EXPECT_EQ(1, cxx14::get<0>(src).v);
    EXPECT_EQ(2, cxx14::get<1>(src).v);
  }
  EXPECT_EQ(0, ThrowingCopy::live);
}
