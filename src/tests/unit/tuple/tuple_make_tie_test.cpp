// make_tuple / tie / ignore / forward_as_tuple / piecewise_construct（C++98 黑盒；
// [tuple.creation] 20.4.2.4、[tuple.helper]）。
//
// 覆盖契约：
//   * make_tuple 0~8 元：decay 语义（引用/数组/字符串字面量/const）、tag 移动载体；
//   * tie 0~8 元：tuple<T&...> 绑定 + 赋值（含 ignore 占位、跨值类型转换赋值）；
//   * forward_as_tuple 0~8 元：C++98 载体 tuple<T&...>，get 返回引用；
//   * piecewise_construct_t / piecewise_construct 可见（pair piecewise 构造属
//     utility 模块边界，本轮不实现——矩阵记录）。
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>

#include <gtest/gtest.h>

namespace
{

struct Movable
{
  int v;
  Movable() : v(-1) {}
  explicit Movable(int x) : v(x) {}
  Movable(const Movable &o) : v(o.v) {}
  Movable(const cxx14::tag<Movable> &o) : v(o.get().v) { o.get().v = -9; }
};

// make_tuple 结果元素类型探测（重载标签；C++98 无 decltype）
inline int literal_kind(const cxx14::tuple<const char *, int> &) { return 1; }
inline int literal_kind(const cxx14::tuple<char *, int> &) { return 2; }
inline int array_kind(const cxx14::tuple<int *, int> &) { return 1; }
inline int array_kind(const cxx14::tuple<const int *, int> &) { return 2; }
inline int ref_decay_kind(const cxx14::tuple<int> &) { return 1; }
inline int ref_decay_kind(const cxx14::tuple<int &> &) { return 2; }

} // namespace

TEST(TupleMakeTie, MakeTupleArities)
{
  // 0~8 元
  cxx14::tuple<> t0 = cxx14::make_tuple();
  EXPECT_TRUE((cxx14::tuple_size<cxx14::tuple<> >::value == 0));
  (void)t0;

  cxx14::tuple<int> t1 = cxx14::make_tuple(1);
  cxx14::tuple<int, int> t2 = cxx14::make_tuple(1, 2);
  cxx14::tuple<int, int, int> t3 = cxx14::make_tuple(1, 2, 3);
  cxx14::tuple<int, int, int, int> t4 = cxx14::make_tuple(1, 2, 3, 4);
  cxx14::tuple<int, int, int, int, int> t5 = cxx14::make_tuple(1, 2, 3, 4, 5);
  cxx14::tuple<int, int, int, int, int, int> t6 =
      cxx14::make_tuple(1, 2, 3, 4, 5, 6);
  cxx14::tuple<int, int, int, int, int, int, int> t7 =
      cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7);
  cxx14::tuple<int, int, int, int, int, int, int, int> t8 =
      cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8);

  EXPECT_EQ(1, cxx14::get<0>(t1));
  EXPECT_EQ(2, cxx14::get<1>(t2));
  EXPECT_EQ(3, cxx14::get<2>(t3));
  EXPECT_EQ(4, cxx14::get<3>(t4));
  EXPECT_EQ(5, cxx14::get<4>(t5));
  EXPECT_EQ(6, cxx14::get<5>(t6));
  EXPECT_EQ(7, cxx14::get<6>(t7));
  EXPECT_EQ(8, cxx14::get<7>(t8));

  // 混合类型 + cv
  const int ci = 5;
  cxx14::tuple<int, double, char> mixed = cxx14::make_tuple(ci, 2.5, 'x');
  EXPECT_EQ(5, cxx14::get<0>(mixed));
  EXPECT_EQ(2.5, cxx14::get<1>(mixed));
  EXPECT_EQ('x', cxx14::get<2>(mixed));

  // decay：引用实参 -> 值类型
  int x = 7;
  cxx14::tuple<int> decayed = cxx14::make_tuple(x);
  EXPECT_EQ(1, ref_decay_kind(cxx14::make_tuple(x)));
  decayed = cxx14::make_tuple(x);
  EXPECT_EQ(7, cxx14::get<0>(decayed));
}

TEST(TupleMakeTie, MakeTupleDecayArraysAndLiterals)
{
  // BUG-TUPLE-002：字符串字面量必须可编译且元素类型 const char*
  cxx14::tuple<const char *, int> t = cxx14::make_tuple("abc", 3);
  EXPECT_EQ(3, cxx14::get<1>(t));
  EXPECT_EQ('a', cxx14::get<0>(t)[0]);
  EXPECT_EQ(1, literal_kind(cxx14::make_tuple("abc", 1)));

  cxx14::tuple<const char *> solo = cxx14::make_tuple("xyz");
  EXPECT_EQ('y', cxx14::get<0>(solo)[1]);

  // 非 const 数组左值 -> T*
  int arr[3] = {1, 2, 3};
  cxx14::tuple<int *, int> ta = cxx14::make_tuple(arr, 2);
  EXPECT_EQ(1, cxx14::get<0>(ta)[0]);
  EXPECT_EQ(1, array_kind(cxx14::make_tuple(arr, 2)));

  // const 数组左值 -> const T*
  const int carr[2] = {5, 6};
  cxx14::tuple<const int *, int> tca = cxx14::make_tuple(carr, 1);
  EXPECT_EQ(5, cxx14::get<0>(tca)[0]);
  EXPECT_EQ(2, array_kind(cxx14::make_tuple(carr, 1)));
}

TEST(TupleMakeTie, TagMoveCarrier)
{
  // make_tuple(tag<X>)：结果元素类型是 X，源被搬空
  Movable m(5);
  cxx14::tuple<Movable> a = cxx14::make_tuple(cxx14::move(m));
  EXPECT_EQ(5, cxx14::get<0>(a).v);
  EXPECT_EQ(-9, m.v);

  // 8 元含 tag 载体
  Movable m8(8);
  cxx14::tuple<int, int, int, int, int, int, int, Movable> t8 =
      cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, cxx14::move(m8));
  EXPECT_EQ(8, cxx14::get<7>(t8).v);
  EXPECT_EQ(-9, m8.v);
}

TEST(TupleMakeTie, TieAritiesAndAssignment)
{
  // 0 元
  cxx14::tie();

  // 1~8 元绑定 + 写穿
  int a1 = 0;
  cxx14::tie(a1) = cxx14::make_tuple(1);
  EXPECT_EQ(1, a1);

  int a = 0, b = 0, c = 0, d = 0, e = 0, f = 0, g = 0, h = 0;
  cxx14::tie(a, b) = cxx14::make_tuple(1, 2);
  cxx14::tie(a, b, c) = cxx14::make_tuple(1, 2, 3);
  cxx14::tie(a, b, c, d) = cxx14::make_tuple(1, 2, 3, 4);
  cxx14::tie(a, b, c, d, e) = cxx14::make_tuple(1, 2, 3, 4, 5);
  cxx14::tie(a, b, c, d, e, f) = cxx14::make_tuple(1, 2, 3, 4, 5, 6);
  cxx14::tie(a, b, c, d, e, f, g) = cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7);
  cxx14::tie(a, b, c, d, e, f, g, h) =
      cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(1, a);
  EXPECT_EQ(8, h);

  // 引用类型：tie 返回 tuple<T&...>（C++98 用显式类型验证同名语义）
  cxx14::tuple<int &> tr = cxx14::tie(a);
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, cxx14::tuple<int &> >::type,
                              int &>::value));
  cxx14::get<0>(tr) = 5;
  EXPECT_EQ(5, a);

  // 跨值类型转换赋值
  int i = 0;
  double dd = 0;
  cxx14::tie(i, dd) = cxx14::make_tuple(3, 4.5);
  EXPECT_EQ(3, i);
  EXPECT_EQ(4.5, dd);

  // ignore 占位
  int x = 0;
  char ch = 0;
  cxx14::tie(x, cxx14::ignore, ch) = cxx14::make_tuple(7, 8.5, 'q');
  EXPECT_EQ(7, x);
  EXPECT_EQ('q', ch);
  cxx14::ignore = 42; // 任意可赋值给 ignore
}

TEST(TupleMakeTie, ForwardAsTuple)
{
  // 0 元
  cxx14::forward_as_tuple();

  // 1~8 元：C++98 载体 tuple<T&...>，get 返回引用
  int x = 5;
  cxx14::tuple<int &> f1 = cxx14::forward_as_tuple(x);
  cxx14::get<0>(f1) = 6;
  EXPECT_EQ(6, x);

  int a = 1, b = 2, c = 3, d = 4, e = 5, f = 6, g = 7, h = 8;
  cxx14::tuple<int &, int &> c2 = cxx14::forward_as_tuple(a, b);
  cxx14::tuple<int &, int &, int &> c3 = cxx14::forward_as_tuple(a, b, c);
  cxx14::tuple<int &, int &, int &, int &> c4 =
      cxx14::forward_as_tuple(a, b, c, d);
  cxx14::tuple<int &, int &, int &, int &, int &> c5 =
      cxx14::forward_as_tuple(a, b, c, d, e);
  cxx14::tuple<int &, int &, int &, int &, int &, int &> c6 =
      cxx14::forward_as_tuple(a, b, c, d, e, f);
  cxx14::tuple<int &, int &, int &, int &, int &, int &, int &> c7 =
      cxx14::forward_as_tuple(a, b, c, d, e, f, g);
  cxx14::tuple<int &, int &, int &, int &, int &, int &, int &, int &> c8 =
      cxx14::forward_as_tuple(a, b, c, d, e, f, g, h);

  cxx14::get<0>(c2) = 10;
  cxx14::get<7>(c8) = 80;
  EXPECT_EQ(10, a);
  EXPECT_EQ(80, h);
  EXPECT_EQ(80, cxx14::get<7>(c8));

  // 与 tie 一样可作为赋值目标
  cxx14::forward_as_tuple(a, b) = cxx14::make_tuple(100, 200);
  EXPECT_EQ(100, a);
  EXPECT_EQ(200, b);
}

TEST(TupleMakeTie, PiecewiseConstructVisible)
{
  cxx14::piecewise_construct_t pc;
  (void)pc;
  const cxx14::piecewise_construct_t &pcr = cxx14::piecewise_construct;
  (void)pcr;
}
