// tuple get / tuple_size / tuple_element（C++98 黑盒；[tuple.helper] 20.4.2.5-6、
// [tuple.elem] 20.4.2.6、[tuple.helper] pair 特化）。
//
// 覆盖契约：
//   * get<I> 左值/const/`tag<tuple>` 三形态，0~7 索引、可写性、返回引用身份；
//   * get<T> 按类型取（唯一类型；const tuple 返回 const&）；
//   * tuple_size / tuple_element 对 0~8 元 tuple 与 cv 限定形式；
//   * pair 的 tuple 接口（tuple_size/tuple_element/get/swap，经 utility 转发）；
//   * 引用元素 get 返回引用（写穿源对象）。
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp> // pair 的 tuple 接口（pair 模块聚合头）

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

struct Point
{
  int x;
  int y;
  Point() : x(0), y(0) {}
  Point(int a, int b) : x(a), y(b) {}
  bool operator==(const Point &o) const { return x == o.x && y == o.y; }
};

// get 返回类型探测（C++98 重载标签）：int& = 1，const int& = 2
inline int get_type_kind(int &) { return 1; }
inline int get_type_kind(const int &) { return 2; }

} // namespace

TEST(TupleGetTraits, GetByIndexMutableAndConst)
{
  cxx14::tuple<int, double, Point> t(1, 2.5, Point(3, 4));

  // 可写
  cxx14::get<0>(t) = 10;
  EXPECT_EQ(10, cxx14::get<0>(t));
  cxx14::get<1>(t) = 20.5;
  EXPECT_EQ(20.5, cxx14::get<1>(t));
  cxx14::get<2>(t).x = 30;
  EXPECT_EQ(30, cxx14::get<2>(t).x);

  // const 形态
  const cxx14::tuple<int, double, Point> ct(1, 2.5, Point(3, 4));
  EXPECT_EQ(1, cxx14::get<0>(ct));
  EXPECT_EQ(2.5, cxx14::get<1>(ct));
  EXPECT_EQ(3, cxx14::get<2>(ct).x);

  // 返回类型：非 const 为 T&，const 为 const T&（C++98 用重载标签探测）
  EXPECT_EQ(1, get_type_kind(cxx14::get<0>(t)));
  EXPECT_EQ(2, get_type_kind(cxx14::get<0>(ct)));
}

TEST(TupleGetTraits, GetByIndexArities)
{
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
  EXPECT_EQ(2, cxx14::get<1>(t2));
  EXPECT_EQ(3, cxx14::get<2>(t3));
  EXPECT_EQ(4, cxx14::get<3>(t4));
  EXPECT_EQ(5, cxx14::get<4>(t5));
  EXPECT_EQ(6, cxx14::get<5>(t6));
  EXPECT_EQ(7, cxx14::get<6>(t7));
  EXPECT_EQ(8, cxx14::get<7>(t8));
}

TEST(TupleGetTraits, GetByType)
{
  cxx14::tuple<int, double> t(1, 2.5);
  EXPECT_EQ(1, cxx14::get<int>(t));
  EXPECT_EQ(2.5, cxx14::get<double>(t));

  // 可写
  cxx14::get<int>(t) = 9;
  EXPECT_EQ(9, cxx14::get<int>(t));

  // const 形态
  const cxx14::tuple<int, double> ct(11, 12.5);
  EXPECT_EQ(11, cxx14::get<int>(ct));
  EXPECT_EQ(12.5, cxx14::get<double>(ct));

  // 引用元素：get<T> 返回引用
  int x = 5;
  cxx14::tuple<int &> tr(x);
  cxx14::get<int &>(tr) = 6;
  EXPECT_EQ(6, x);

  // 8 元下按类型取唯一元素
  cxx14::tuple<int, char, double, long, short, unsigned, float, bool> t8(
      1, 'c', 2.5, 3L, static_cast<short>(4), 5u, 6.5f, true);
  EXPECT_EQ(3L, cxx14::get<long>(t8));
  EXPECT_EQ(6.5f, cxx14::get<float>(t8));
}

TEST(TupleGetTraits, GetRvalueTagForm)
{
  // tag<tuple> 形态：返回元素左值引用（可继续 move 消费）
  cxx14::tuple<int, double> t(1, 2.5);
  cxx14::get<0>(cxx14::move(t)) = 42;
  EXPECT_EQ(42, cxx14::get<0>(t));

  cxx14::tuple<int, double> t2(7, 8.5);
  EXPECT_EQ(8.5, cxx14::get<1>(cxx14::move(t2)));

  // 8 元 tag 形态
  cxx14::tuple<int, int, int, int, int, int, int, int> t8(1, 2, 3, 4, 5, 6, 7,
                                                          8);
  EXPECT_EQ(8, cxx14::get<7>(cxx14::move(t8)));
}

TEST(TupleGetTraits, ReferenceElementIdentity)
{
  int x = 1, y = 2;
  cxx14::tuple<int &, int &> tr(x, y);
  EXPECT_TRUE(&cxx14::get<0>(tr) == &x);
  EXPECT_TRUE(&cxx14::get<1>(tr) == &y);

  cxx14::get<0>(tr) = 10;
  EXPECT_EQ(10, x);

  // const 引用元素
  const int ci = 3;
  cxx14::tuple<const int &> tcr(ci);
  EXPECT_TRUE(&cxx14::get<0>(tcr) == &ci);
  EXPECT_EQ(3, cxx14::get<0>(tcr));

  // 引用元素的 const tuple：仍返回 int&（引用本身是 const 的，引用对象可写）
  const cxx14::tuple<int &> ctr(x);
  cxx14::get<0>(ctr) = 11;
  EXPECT_EQ(11, x);
}

TEST(TupleGetTraits, TupleSizeAndElementTraits)
{
  // tuple_size 0~8
  EXPECT_TRUE((cxx14::tuple_size<cxx14::tuple<> >::value == 0));
  EXPECT_TRUE((cxx14::tuple_size<cxx14::tuple<int> >::value == 1));
  EXPECT_TRUE((cxx14::tuple_size<cxx14::tuple<int, int> >::value == 2));
  EXPECT_TRUE((cxx14::tuple_size<cxx14::tuple<int, int, int> >::value == 3));
  EXPECT_TRUE(
      (cxx14::tuple_size<cxx14::tuple<int, int, int, int> >::value == 4));
  EXPECT_TRUE(
      (cxx14::tuple_size<cxx14::tuple<int, int, int, int, int> >::value == 5));
  EXPECT_TRUE((cxx14::tuple_size<
                  cxx14::tuple<int, int, int, int, int, int> >::value == 6));
  EXPECT_TRUE((cxx14::tuple_size<
                  cxx14::tuple<int, int, int, int, int, int, int> >::value ==
              7));
  EXPECT_TRUE((cxx14::tuple_size<
                  cxx14::tuple<int, int, int, int, int, int, int, int> >::value ==
              8));

  // tuple_element：类型正确
  EXPECT_TRUE((cxx14::is_same<
                  cxx14::tuple_element<0, cxx14::tuple<int, double> >::type,
                  int>::value));
  EXPECT_TRUE((cxx14::is_same<
                  cxx14::tuple_element<1, cxx14::tuple<int, double> >::type,
                  double>::value));
  EXPECT_TRUE((cxx14::is_same<
                  cxx14::tuple_element<
                      7, cxx14::tuple<int, int, int, int, int, int, int, char> >::
                      type,
                  char>::value));

  // cv 限定形式
  EXPECT_TRUE((cxx14::tuple_size<const cxx14::tuple<int, double> >::value == 2));
  EXPECT_TRUE((cxx14::tuple_size<volatile cxx14::tuple<int, double> >::value ==
              2));
  EXPECT_TRUE((cxx14::tuple_size<
                  const volatile cxx14::tuple<int, double> >::value == 2));
  EXPECT_TRUE((cxx14::is_same<
                  cxx14::tuple_element<0, const cxx14::tuple<int, double> >::type,
                  const int>::value));
  EXPECT_TRUE((cxx14::is_same<
                  cxx14::tuple_element<
                      1, const cxx14::tuple<int, double> >::type,
                  const double>::value));

  // 引用元素 tuple_element 保留引用
  EXPECT_TRUE((cxx14::is_same<
                  cxx14::tuple_element<0, cxx14::tuple<int &> >::type,
                  int &>::value));
}

TEST(TupleGetTraits, PairTupleInterface)
{
  cxx14::pair<int, double> p(1, 2.5);
  EXPECT_EQ(1, cxx14::get<0>(p));
  EXPECT_EQ(2.5, cxx14::get<1>(p));
  EXPECT_TRUE((cxx14::tuple_size<cxx14::pair<int, double> >::value == 2));
  EXPECT_TRUE((cxx14::is_same<
                  cxx14::tuple_element<1, cxx14::pair<int, double> >::type,
                  double>::value));
  EXPECT_TRUE(
      (cxx14::tuple_size<const cxx14::pair<int, double> >::value == 2));

  // get 可写 + 交换
  cxx14::get<0>(p) = 3;
  EXPECT_EQ(3, cxx14::get<0>(p));
  cxx14::pair<int, double> q(7, 8.5);
  cxx14::swap(p, q);
  EXPECT_EQ(7, cxx14::get<0>(p));
  EXPECT_EQ(2.5, cxx14::get<1>(q));
}
