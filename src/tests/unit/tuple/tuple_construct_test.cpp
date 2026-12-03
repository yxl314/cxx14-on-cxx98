// tuple 构造族 + 嵌套类型（C++98 黑盒；标准 [tuple] 20.4 / [tuple.tuple] 20.4.2）。
//
// 覆盖契约：
//   * 0~8 元默认构造/逐元素构造（explicit）/拷贝构造/拷贝赋值；
//   * 转换拷贝构造/转换拷贝赋值（同元数、元素可转换，1~8 元）；
//   * tag 移动构造/移动赋值 + 转换移动构造/转换移动赋值（BUG-TUPLE-004/005/006）；
//   * 引用元素 tuple<T&>、const 元素 tuple<const T>、空元素 tuple<>；
//   * tuple<T1,T2> 的 pair 互操作构造/赋值（BUG-TUPLE-008，pair 右值用 tag 载体）；
//   * 元素构造抛出时已构造元素的析构（基础异常保证）。
#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

// 构造/析构计数类型（验证异常安全与移动语义）
struct Tracked
{
  static int constructed;
  static int destroyed;
  static int copies;
  static int throw_on_copy; // 1-based，第 N 次拷贝构造抛异常

  int value;

  Tracked() : value(0) { ++constructed; }
  explicit Tracked(int v) : value(v) { ++constructed; }
  Tracked(const Tracked &o) : value(o.value)
  {
    ++copies;
    if (throw_on_copy != 0 && copies == throw_on_copy)
      throw 42;
    ++constructed;
  }
  Tracked(const cxx14::tag<Tracked> &o) : value(o.get().value)
  {
    o.get().value = -1;
    ++constructed;
  }
  ~Tracked() { ++destroyed; }

  Tracked &operator=(const Tracked &o)
  {
    value = o.value;
    return *this;
  }
  Tracked &operator=(const cxx14::tag<Tracked> &o)
  {
    value = o.get().value;
    o.get().value = -1;
    return *this;
  }

  static void reset()
  {
    constructed = 0;
    destroyed = 0;
    copies = 0;
    throw_on_copy = 0;
  }
};
int Tracked::constructed = 0;
int Tracked::destroyed = 0;
int Tracked::copies = 0;
int Tracked::throw_on_copy = 0;

// 仅 tag 移动入口的 move-only 元素（拷贝私有）
struct MoveOnly
{
  int value;
  MoveOnly() : value(0) {}
  explicit MoveOnly(int v) : value(v) {}
  MoveOnly(const cxx14::tag<MoveOnly> &o) : value(o.get().value)
  {
    o.get().value = -1;
  }
  MoveOnly &operator=(const cxx14::tag<MoveOnly> &o)
  {
    value = o.get().value;
    o.get().value = -1;
    return *this;
  }

private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};

struct Empty
{
};

// 可转换元素：int/char -> long/double
struct Convertible
{
  int v;
  Convertible() : v(0) {}
  explicit Convertible(int x) : v(x) {}
  operator long() const { return static_cast<long>(v); }
};

} // namespace

TEST(TupleConstruct, DefaultAndElementwiseArities)
{
  // 0 元
  cxx14::tuple<> t0;
  (void)t0;
  EXPECT_TRUE((cxx14::tuple_size<cxx14::tuple<> >::value == 0));

  // 1~8 元逐元素构造（explicit + 值正确）
  cxx14::tuple<int> t1(1);
  cxx14::tuple<int, int> t2(1, 2);
  cxx14::tuple<int, int, int> t3(1, 2, 3);
  cxx14::tuple<int, int, int, int> t4(1, 2, 3, 4);
  cxx14::tuple<int, int, int, int, int> t5(1, 2, 3, 4, 5);
  cxx14::tuple<int, int, int, int, int, int> t6(1, 2, 3, 4, 5, 6);
  cxx14::tuple<int, int, int, int, int, int, int> t7(1, 2, 3, 4, 5, 6, 7);
  cxx14::tuple<int, int, int, int, int, int, int, int> t8(1, 2, 3, 4, 5, 6, 7,
                                                          8);
  EXPECT_EQ(1, cxx14::get<0>(t1));
  EXPECT_EQ(1, cxx14::get<0>(t2));
  EXPECT_EQ(2, cxx14::get<1>(t2));
  EXPECT_EQ(3, cxx14::get<2>(t3));
  EXPECT_EQ(4, cxx14::get<3>(t4));
  EXPECT_EQ(5, cxx14::get<4>(t5));
  EXPECT_EQ(6, cxx14::get<5>(t6));
  EXPECT_EQ(7, cxx14::get<6>(t7));
  EXPECT_EQ(8, cxx14::get<7>(t8));

  // 混合类型 + 默认构造
  cxx14::tuple<int, double, Empty> mixed(3, 4.5, Empty());
  EXPECT_EQ(3, cxx14::get<0>(mixed));
  EXPECT_EQ(4.5, cxx14::get<1>(mixed));

  // 默认构造：元素值初始化（内建类型为 0）
  cxx14::tuple<int, double> def;
  EXPECT_EQ(0, cxx14::get<0>(def));
  EXPECT_EQ(0.0, cxx14::get<1>(def));

  // 0 元 tuple 可默认构造/拷贝
  cxx14::tuple<> e;
  cxx14::tuple<> e2(e);
  (void)e2;
}

TEST(TupleConstruct, CopyAndConvertingCopy)
{
  // 拷贝构造/赋值
  cxx14::tuple<int, double> a(1, 2.5);
  cxx14::tuple<int, double> b(a);
  cxx14::get<0>(b) = 9;
  EXPECT_EQ(1, cxx14::get<0>(a));
  b = a;
  EXPECT_EQ(1, cxx14::get<0>(b));

  // 同元数转换拷贝构造（int,double -> long,double）
  cxx14::tuple<long, double> c(a);
  EXPECT_EQ(1L, cxx14::get<0>(c));
  EXPECT_EQ(2.5, cxx14::get<1>(c));

  // 转换拷贝赋值
  cxx14::tuple<long, double> d(0, 0.0);
  d = a;
  EXPECT_EQ(1L, cxx14::get<0>(d));
  EXPECT_EQ(2.5, cxx14::get<1>(d));

  // 1 元与 2~8 元转换拷贝构造
  cxx14::tuple<int> s1(7);
  cxx14::tuple<long> s1c(s1);
  EXPECT_EQ(7L, cxx14::get<0>(s1c));

  cxx14::tuple<int, int, int> s3(1, 2, 3);
  cxx14::tuple<long, long, long> s3c(s3);
  EXPECT_EQ(3L, cxx14::get<2>(s3c));

  cxx14::tuple<int, int, int, int, int, int, int, int> s8(1, 2, 3, 4, 5, 6,
                                                          7, 8);
  cxx14::tuple<long, long, long, long, long, long, long, long> s8c(s8);
  EXPECT_EQ(8L, cxx14::get<7>(s8c));

  // 用户自定义转换（Convertible -> long）
  cxx14::tuple<Convertible, int> cv(Convertible(5), 6);
  cxx14::tuple<long, int> cvc(cv);
  EXPECT_EQ(5L, cxx14::get<0>(cvc));
  EXPECT_EQ(6, cxx14::get<1>(cvc));
}

TEST(TupleConstruct, TagMoveConstructors)
{
  // tag 移动构造：元素走 tag 入口（源被搬空）
  Tracked::reset();
  Tracked m(5);
  cxx14::tuple<Tracked> a(cxx14::move(m));
  EXPECT_EQ(5, cxx14::get<0>(a).value);
  EXPECT_EQ(-1, m.value);

  // 整体 tuple 移动（tag<tuple>）
  cxx14::tuple<Tracked> b(cxx14::move(a));
  EXPECT_EQ(5, cxx14::get<0>(b).value);
  EXPECT_EQ(-1, cxx14::get<0>(a).value);

  // 1~8 元 tag 移动构造（内建类型：拷贝语义等价）
  cxx14::tuple<int> i1(1);
  cxx14::tuple<int> i1m(cxx14::move(i1));
  EXPECT_EQ(1, cxx14::get<0>(i1m));
  cxx14::tuple<int, int, int, int, int, int, int, int> i8(1, 2, 3, 4, 5, 6,
                                                          7, 8);
  cxx14::tuple<int, int, int, int, int, int, int, int> i8m(cxx14::move(i8));
  EXPECT_EQ(8, cxx14::get<7>(i8m));

  // 引用元素移动构造：必须绑定原 referent（BUG-TUPLE-004）
  int x = 1, y = 2;
  cxx14::tuple<int &> r(x);
  cxx14::tuple<int &> rm(cxx14::move(r));
  EXPECT_TRUE(&cxx14::get<0>(rm) == &x);
  cxx14::get<0>(rm) = 42;
  EXPECT_EQ(42, x);

  cxx14::tuple<int &, int &> r2(x, y);
  cxx14::tuple<int &, int &> r2m(cxx14::move(r2));
  EXPECT_TRUE(&cxx14::get<0>(r2m) == &x);
  EXPECT_TRUE(&cxx14::get<1>(r2m) == &y);
}

TEST(TupleConstruct, ConvertingMoveConstructors)
{
  // 2~8 元转换移动构造（BUG-TUPLE-005：7 处 _M_tail 取错类）
  cxx14::tuple<int, int> a2(1, 2);
  cxx14::tuple<long, long> b2(cxx14::move(a2));
  EXPECT_EQ(1L, cxx14::get<0>(b2));
  EXPECT_EQ(2L, cxx14::get<1>(b2));

  cxx14::tuple<int, char, double> a3(3, 'c', 4.5);
  cxx14::tuple<long, char, double> b3(cxx14::move(a3));
  EXPECT_EQ(3L, cxx14::get<0>(b3));
  EXPECT_EQ('c', cxx14::get<1>(b3));
  EXPECT_EQ(4.5, cxx14::get<2>(b3));

  cxx14::tuple<int, int, int, int> a4(1, 2, 3, 4);
  cxx14::tuple<long, long, long, long> b4(cxx14::move(a4));
  EXPECT_EQ(4L, cxx14::get<3>(b4));

  cxx14::tuple<int, int, int, int, int> a5(1, 2, 3, 4, 5);
  cxx14::tuple<long, long, long, long, long> b5(cxx14::move(a5));
  EXPECT_EQ(5L, cxx14::get<4>(b5));

  cxx14::tuple<int, int, int, int, int, int> a6(1, 2, 3, 4, 5, 6);
  cxx14::tuple<long, long, long, long, long, long> b6(cxx14::move(a6));
  EXPECT_EQ(6L, cxx14::get<5>(b6));

  cxx14::tuple<int, int, int, int, int, int, int> a7(1, 2, 3, 4, 5, 6, 7);
  cxx14::tuple<long, long, long, long, long, long, long> b7(cxx14::move(a7));
  EXPECT_EQ(7L, cxx14::get<6>(b7));

  cxx14::tuple<int, int, int, int, int, int, int, int> a8(1, 2, 3, 4, 5, 6, 7,
                                                          8);
  cxx14::tuple<long, long, long, long, long, long, long, long> b8(
      cxx14::move(a8));
  EXPECT_EQ(8L, cxx14::get<7>(b8));

  // 非平凡 tag 移动元素 + 元素类型转换：源被搬空
  Tracked m(5);
  cxx14::tuple<Tracked, int> am(cxx14::move(m), 1);
  cxx14::tuple<Tracked, long> bm(cxx14::move(am));
  EXPECT_EQ(5, cxx14::get<0>(bm).value);
  EXPECT_EQ(-1, cxx14::get<0>(am).value);
}

TEST(TupleConstruct, MoveAssignments)
{
  // 同类型 tag 移动赋值
  Tracked::reset();
  Tracked m(5);
  cxx14::tuple<Tracked> a(cxx14::move(m));
  cxx14::tuple<Tracked> b;
  b = cxx14::move(a);
  EXPECT_EQ(5, cxx14::get<0>(b).value);
  EXPECT_EQ(-1, cxx14::get<0>(a).value);

  // 转换移动赋值（BUG-TUPLE-006）
  cxx14::tuple<int, double> c(1, 2.5);
  cxx14::tuple<long, double> d(0, 0.0);
  d = cxx14::move(c);
  EXPECT_EQ(1L, cxx14::get<0>(d));
  EXPECT_EQ(2.5, cxx14::get<1>(d));

  cxx14::tuple<int, int, int> c3(7, 8, 9);
  cxx14::tuple<long, long, long> d3(0, 0, 0);
  d3 = cxx14::move(c3);
  EXPECT_EQ(9L, cxx14::get<2>(d3));

  cxx14::tuple<int, int, int, int, int, int, int, int> c8(1, 2, 3, 4, 5, 6, 7,
                                                          8);
  cxx14::tuple<long, long, long, long, long, long, long, long> d8;
  d8 = cxx14::move(c8);
  EXPECT_EQ(8L, cxx14::get<7>(d8));

  // 非平凡 tag 移动元素：赋值走移动，源被搬空
  Tracked m2(5);
  cxx14::tuple<Tracked, int> am(cxx14::move(m2), 1);
  cxx14::tuple<Tracked, long> bm;
  bm = cxx14::move(am);
  EXPECT_EQ(5, cxx14::get<0>(bm).value);
  EXPECT_EQ(-1, cxx14::get<0>(am).value);
}

TEST(TupleConstruct, ReferenceConstAndEmptyElements)
{
  // 引用元素
  int x = 1;
  char c = 'x';
  cxx14::tuple<int &, char &> tr(x, c);
  cxx14::get<0>(tr) = 2;
  cxx14::get<1>(tr) = 'y';
  EXPECT_EQ(2, x);
  EXPECT_EQ('y', c);

  // const 元素：只读
  cxx14::tuple<const int> tc(3);
  EXPECT_EQ(3, cxx14::get<0>(tc));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, cxx14::tuple<const int> >::type,
                              const int>::value));

  // 引用元素拷贝：仍绑定同一对象
  cxx14::tuple<int &, char &> trc(tr);
  cxx14::get<0>(trc) = 5;
  EXPECT_EQ(5, x);

  // 空元素 + EBO 尺寸（BUG-TUPLE-009）
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<cxx14::tuple<>, int>));
  EXPECT_EQ(static_cast<std::size_t>(1), sizeof(cxx14::tuple<cxx14::tuple<> >));
  cxx14::tuple<cxx14::tuple<>, int> eb(cxx14::tuple<>(), 3);
  EXPECT_EQ(3, cxx14::get<1>(eb));

  // 空类型元素 EBO
  EXPECT_EQ(static_cast<std::size_t>(1), sizeof(cxx14::tuple<Empty>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<Empty, int>));
}

TEST(TupleConstruct, PairInterop)
{
  // pair -> tuple 构造（BUG-TUPLE-008）
  cxx14::pair<int, double> p(1, 2.5);
  cxx14::tuple<int, double> a(p);
  EXPECT_EQ(1, cxx14::get<0>(a));
  EXPECT_EQ(2.5, cxx14::get<1>(a));

  // 元素类型可转换的 pair
  cxx14::pair<long, float> q(3, 4.5f);
  cxx14::tuple<int, double> b(q);
  EXPECT_EQ(3, cxx14::get<0>(b));
  EXPECT_EQ(4.5, cxx14::get<1>(b));

  // pair -> tuple 赋值
  cxx14::tuple<int, double> c(0, 0.0);
  c = p;
  EXPECT_EQ(1, cxx14::get<0>(c));
  EXPECT_EQ(2.5, cxx14::get<1>(c));

  // pair 右值（tag 载体）构造/赋值
  cxx14::pair<int, double> p2(7, 8.5);
  cxx14::tuple<int, double> d(cxx14::move(p2));
  EXPECT_EQ(7, cxx14::get<0>(d));
  EXPECT_EQ(8.5, cxx14::get<1>(d));

  cxx14::tuple<int, double> e(0, 0.0);
  cxx14::pair<int, double> p3(9, 9.5);
  e = cxx14::move(p3);
  EXPECT_EQ(9, cxx14::get<0>(e));
  EXPECT_EQ(9.5, cxx14::get<1>(e));

  // tie = make_pair（tuple 的 operator=(const pair&)）
  int i = 0;
  double dd = 0;
  cxx14::tie(i, dd) = cxx14::make_pair(4, 5.5);
  EXPECT_EQ(4, i);
  EXPECT_EQ(5.5, dd);
}

TEST(TupleConstruct, ExceptionSafetyDestroysConstructed)
{
  // 逐元素构造：第 2 次元素拷贝构造抛异常 -> 已构造的元素必须析构，
  // 不泄漏（基础异常保证）。基类链先构造尾元素（元素 1）再构造元素 0，
  // 故抛在第 2 次拷贝时元素 1 已完成构造、必须被析构。
  Tracked a(1);
  Tracked::reset();
  Tracked::throw_on_copy = 2;
  bool threw = false;
  try
  {
    cxx14::tuple<Tracked, Tracked> t(a, a);
  }
  catch (int)
  {
    threw = true;
  }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1, Tracked::constructed);
  EXPECT_EQ(1, Tracked::destroyed);

  // 第 1 次元素拷贝构造抛异常（尾基类 _Inherited 构造抛出，无已构造元素）
  Tracked::reset();
  Tracked::throw_on_copy = 1;
  threw = false;
  try
  {
    cxx14::tuple<Tracked, Tracked> t(a, a);
  }
  catch (int)
  {
    threw = true;
  }
  EXPECT_TRUE(threw);
  EXPECT_EQ(0, Tracked::constructed);
  EXPECT_EQ(0, Tracked::destroyed);

  // 拷贝赋值：元素赋值抛异常时 tuple 本身仍可析构（不崩）
  Tracked::reset();
  Tracked b1(1), b2(2);
  cxx14::tuple<Tracked> tb1(b1);
  cxx14::tuple<Tracked> tb2(b2);
  tb1 = tb2;
  EXPECT_EQ(2, cxx14::get<0>(tb1).value);
}

TEST(TupleConstruct, MoveOnlyElements)
{
  // move-only 元素：仅 tag 移动入口
  MoveOnly m(11);
  cxx14::tuple<MoveOnly> a(cxx14::move(m));
  EXPECT_EQ(11, cxx14::get<0>(a).value);
  EXPECT_EQ(-1, m.value);

  cxx14::tuple<MoveOnly> b(cxx14::move(a));
  EXPECT_EQ(11, cxx14::get<0>(b).value);
  cxx14::tuple<MoveOnly> c;
  c = cxx14::move(b);
  EXPECT_EQ(11, cxx14::get<0>(c).value);
}

// ---------------------------------------------------------------------------
// 补强 hunt2 变异真空洞：tuple traits 特化（tuple.hpp:321/342）、
// 2~5 元拷贝赋值链（tuple.hpp:736/835/934/1033）、get<T> 类型选择正例
// （tuple.hpp:274）。
// ---------------------------------------------------------------------------
namespace
{

template <bool _B>
struct TupleBooleanAssert;
template <>
struct TupleBooleanAssert<true>
{
  typedef int type;
};

// __is_empty_non_tuple 对 tuple 特化必须为 false_type（禁止把 tuple 当 EBO 空基类）
typedef TupleBooleanAssert<
    !cxx14::detail::__is_empty_non_tuple<cxx14::tuple<int, int> >::value>::type
    tuple_trait_check_tuple_is_not_ebo;
// 对普通空类沿用 is_empty 判据
struct TupleEmptyTag
{
};
typedef TupleBooleanAssert<
    cxx14::detail::__is_empty_non_tuple<TupleEmptyTag>::value>::type
    tuple_trait_check_plain_empty;
// is_tuple_type：tuple 特化 true、其它类型 false
typedef TupleBooleanAssert<
    cxx14::detail::is_tuple_type<cxx14::tuple<int> >::value>::type
    tuple_trait_check_is_tuple;
typedef TupleBooleanAssert<
    !cxx14::detail::is_tuple_type<int>::value>::type
    tuple_trait_check_is_not_tuple;

} // namespace

TEST(TupleConstruct, MutationGapTraitsStaticAssertions)
{
  // 静态断言已在编译期执行；运行时再观测一次等价属性，避免空测试。
  EXPECT_FALSE((cxx14::detail::__is_empty_non_tuple<cxx14::tuple<int, int> >::value));
  EXPECT_TRUE(cxx14::detail::__is_empty_non_tuple<TupleEmptyTag>::value);
  EXPECT_TRUE(cxx14::detail::is_tuple_type<cxx14::tuple<int> >::value);
  EXPECT_FALSE(cxx14::detail::is_tuple_type<int>::value);
}

TEST(TupleConstruct, MutationGapCopyAssignmentArities)
{
  // 2 元：全部元素被赋值
  cxx14::tuple<int, int> __a2(1, 2);
  cxx14::tuple<int, int> __b2(3, 4);
  __a2 = __b2;
  EXPECT_EQ(3, cxx14::get<0>(__a2));
  EXPECT_EQ(4, cxx14::get<1>(__a2));

  // 3 元
  cxx14::tuple<int, int, int> __a3(1, 2, 3);
  cxx14::tuple<int, int, int> __b3(4, 5, 6);
  __a3 = __b3;
  EXPECT_EQ(4, cxx14::get<0>(__a3));
  EXPECT_EQ(5, cxx14::get<1>(__a3));
  EXPECT_EQ(6, cxx14::get<2>(__a3));

  // 4 元
  cxx14::tuple<int, int, int, int> __a4(1, 2, 3, 4);
  cxx14::tuple<int, int, int, int> __b4(5, 6, 7, 8);
  __a4 = __b4;
  EXPECT_EQ(5, cxx14::get<0>(__a4));
  EXPECT_EQ(6, cxx14::get<1>(__a4));
  EXPECT_EQ(7, cxx14::get<2>(__a4));
  EXPECT_EQ(8, cxx14::get<3>(__a4));

  // 5 元
  cxx14::tuple<int, int, int, int, int> __a5(1, 2, 3, 4, 5);
  cxx14::tuple<int, int, int, int, int> __b5(6, 7, 8, 9, 10);
  __a5 = __b5;
  EXPECT_EQ(6, cxx14::get<0>(__a5));
  EXPECT_EQ(7, cxx14::get<1>(__a5));
  EXPECT_EQ(8, cxx14::get<2>(__a5));
  EXPECT_EQ(9, cxx14::get<3>(__a5));
  EXPECT_EQ(10, cxx14::get<4>(__a5));
}

TEST(TupleConstruct, MutationGapGetByTypePositive)
{
  // get<T> 按**类型**选择（唯一出现）：__tuple_occurrences == 1 的启用条件
  cxx14::tuple<int, double, int> __t(7, 2.5, 9);
  EXPECT_EQ(2.5, cxx14::get<double>(__t));

  cxx14::tuple<int, double> __u(11, 3.25);
  EXPECT_EQ(11, cxx14::get<int>(__u));
  EXPECT_EQ(3.25, cxx14::get<double>(__u));

  const cxx14::tuple<int, double> __v(13, 4.5);
  EXPECT_EQ(13, cxx14::get<int>(__v));
  EXPECT_EQ(4.5, cxx14::get<double>(__v));
}
