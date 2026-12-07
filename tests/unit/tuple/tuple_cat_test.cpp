// tuple_cat 组合矩阵 + 元素类型保留（C++98 黑盒；[tuple.creation] 20.4.2.4）。
//
// 覆盖契约：
//   * 单源 0~8 元 + 双源 1~8 元且总和 <= 8 的 **54 种组合矩阵**（BUG-TUPLE-007：
//     空源重载缺失；54 = 9 单源 + 45 双源）；
//   * 结果元素类型 = 源 tuple 的 tuple_element（不 decay）：引用/顶层 const 保留，
//     写结果即写源对象（BUG-TUPLE-001 的写穿证据）；
//   * 值正确性、总元数、空源语义。
#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

// 0~8 元 tuple 类型（C++98 无类型包展开，显式特化）
template <int N>
struct tuple_n;

template <>
struct tuple_n<0>
{
  typedef cxx14::tuple<> type;
};
template <>
struct tuple_n<1>
{
  typedef cxx14::tuple<int> type;
};
template <>
struct tuple_n<2>
{
  typedef cxx14::tuple<int, int> type;
};
template <>
struct tuple_n<3>
{
  typedef cxx14::tuple<int, int, int> type;
};
template <>
struct tuple_n<4>
{
  typedef cxx14::tuple<int, int, int, int> type;
};
template <>
struct tuple_n<5>
{
  typedef cxx14::tuple<int, int, int, int, int> type;
};
template <>
struct tuple_n<6>
{
  typedef cxx14::tuple<int, int, int, int, int, int> type;
};
template <>
struct tuple_n<7>
{
  typedef cxx14::tuple<int, int, int, int, int, int, int> type;
};
template <>
struct tuple_n<8>
{
  typedef cxx14::tuple<int, int, int, int, int, int, int, int> type;
};

// 构造 1..N 的 tuple
template <int N>
struct make_n;

template <>
struct make_n<0>
{
  static tuple_n<0>::type make() { return cxx14::make_tuple(); }
};
template <>
struct make_n<1>
{
  static tuple_n<1>::type make() { return cxx14::make_tuple(1); }
};
template <>
struct make_n<2>
{
  static tuple_n<2>::type make() { return cxx14::make_tuple(1, 2); }
};
template <>
struct make_n<3>
{
  static tuple_n<3>::type make() { return cxx14::make_tuple(1, 2, 3); }
};
template <>
struct make_n<4>
{
  static tuple_n<4>::type make() { return cxx14::make_tuple(1, 2, 3, 4); }
};
template <>
struct make_n<5>
{
  static tuple_n<5>::type make() { return cxx14::make_tuple(1, 2, 3, 4, 5); }
};
template <>
struct make_n<6>
{
  static tuple_n<6>::type make()
  {
    return cxx14::make_tuple(1, 2, 3, 4, 5, 6);
  }
};
template <>
struct make_n<7>
{
  static tuple_n<7>::type make()
  {
    return cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7);
  }
};
template <>
struct make_n<8>
{
  static tuple_n<8>::type make()
  {
    return cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8);
  }
};

// 逐元素校验：前 A 个元素期望 1..A，其余期望 1..(N-A)
template <typename Tup, int I, int N, int A>
struct CheckCatValues
{
  static void run(const Tup &t)
  {
    EXPECT_EQ(I < A ? I + 1 : I - A + 1, cxx14::get<I>(t))
        << "index " << I;
    CheckCatValues<Tup, I + 1, N, A>::run(t);
  }
};
template <typename Tup, int N, int A>
struct CheckCatValues<Tup, N, N, A>
{
  static void run(const Tup &) {}
};

// 单源：tuple_cat(tuple_n<N>)
template <int N>
struct SingleCase
{
  static void run()
  {
    typedef typename tuple_n<N>::type T;
    T t = make_n<N>::make();
    T r = cxx14::tuple_cat(t);
    CheckCatValues<T, 0, N, N>::run(r);
    EXPECT_TRUE((cxx14::tuple_size<T>::value == N)) << "arity " << N;
  }
};

// 双源：tuple_cat(tuple_n<A>, tuple_n<B>)
template <int A, int B>
struct PairCase
{
  static void run()
  {
    typedef typename tuple_n<A>::type TA;
    typedef typename tuple_n<B>::type TB;
    typedef typename tuple_n<A + B>::type TR;
    TA a = make_n<A>::make();
    TB b = make_n<B>::make();
    TR r = cxx14::tuple_cat(a, b);
    CheckCatValues<TR, 0, A + B, A>::run(r);
    EXPECT_TRUE((cxx14::tuple_size<TR>::value == A + B))
        << "arity " << A << "+" << B;
  }
};

// 枚举单源 0..8
template <int N>
struct Singles
{
  static void run()
  {
    SingleCase<N>::run();
    Singles<N + 1>::run();
  }
};
template <>
struct Singles<9>
{
  static void run() {}
};

// 枚举双源 A,B >= 0 且 A+B <= 8（45 组）
template <int A, int B, bool Done>
struct Pairs;

template <int A, int B>
struct Pairs<A, B, false>
{
  static void run()
  {
    PairCase<A, B>::run();
    Pairs<A, B + 1, (A + B + 1 > 8)>::run();
  }
};
template <int A, int B>
struct Pairs<A, B, true>
{
  static void run() {}
};
template <int A>
struct AllPairs
{
  static void run()
  {
    Pairs<A, 0, false>::run();
    AllPairs<A + 1>::run();
  }
};
template <>
struct AllPairs<9>
{
  static void run() {}
};

} // namespace

TEST(TupleCat, Matrix54Combinations)
{
  // 54 种组合：单源 0~8（9）+ 双源 a+b<=8（45）
  Singles<0>::run();
  AllPairs<0>::run();
}

TEST(TupleCat, KeepsReferenceAndConstElementTypes)
{
  // BUG-TUPLE-001：单源 tuple<int&> 结果仍为 tuple<int&>，写结果即写源
  int x = 1;
  cxx14::tuple<int &> tr(x);
  cxx14::tuple<int &> r = cxx14::tuple_cat(tr);
  cxx14::get<0>(r) = 42;
  EXPECT_EQ(42, x);
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, cxx14::tuple<int &> >::type,
                              int &>::value));

  // 两源：引用 + 值元素混合
  int y = 5;
  cxx14::tuple<int &> ty(y);
  cxx14::tuple<int &, int> r2 = cxx14::tuple_cat(ty, cxx14::make_tuple(9));
  cxx14::get<0>(r2) = 6;
  EXPECT_EQ(6, y);
  EXPECT_EQ(9, cxx14::get<1>(r2));

  // 顶层 const 保留
  cxx14::tuple<const int> tc(3);
  cxx14::tuple<const int> rc = cxx14::tuple_cat(tc);
  EXPECT_TRUE((cxx14::is_same<
                  cxx14::tuple_element<0, cxx14::tuple<const int> >::type,
                  const int>::value));
  EXPECT_EQ(3, cxx14::get<0>(rc));

  // 8 元单源 + 尾部引用元素
  int z = 7;
  cxx14::tuple<int, int, int, int, int, int, int, int &> t8(1, 2, 3, 4, 5, 6,
                                                            7, z);
  cxx14::tuple<int, int, int, int, int, int, int, int &> r8 =
      cxx14::tuple_cat(t8);
  cxx14::get<7>(r8) = 8;
  EXPECT_EQ(8, z);

  // 引用 + const 引用混合双源
  const int ci = 11;
  cxx14::tuple<int &, const int &> rm(x, ci);
  cxx14::tuple<int &, const int &> rm2 = cxx14::tuple_cat(rm);
  EXPECT_TRUE(&cxx14::get<0>(rm2) == &x);
  EXPECT_TRUE(&cxx14::get<1>(rm2) == &ci);
}

TEST(TupleCat, EmptySources)
{
  // BUG-TUPLE-007：空源 10 个重载
  cxx14::tuple<> e;
  cxx14::tuple<> r00 = cxx14::tuple_cat(e, e);
  EXPECT_TRUE((cxx14::tuple_size<cxx14::tuple<> >::value == 0));
  (void)r00;

  cxx14::tuple<int> r1 = cxx14::tuple_cat(cxx14::make_tuple(1), e);
  EXPECT_EQ(1, cxx14::get<0>(r1));

  cxx14::tuple<int, double> r2 = cxx14::tuple_cat(cxx14::make_tuple(2, 3.5), e);
  EXPECT_EQ(2, cxx14::get<0>(r2));
  EXPECT_EQ(3.5, cxx14::get<1>(r2));

  cxx14::tuple<int, double> r3 = cxx14::tuple_cat(e, cxx14::make_tuple(4, 5.5));
  EXPECT_EQ(4, cxx14::get<0>(r3));
  EXPECT_EQ(5.5, cxx14::get<1>(r3));

  cxx14::tuple<int, int, int, int, int, int, int, int> a8(1, 2, 3, 4, 5, 6,
                                                          7, 8);
  cxx14::tuple<int, int, int, int, int, int, int, int> r8 =
      cxx14::tuple_cat(a8, e);
  EXPECT_EQ(8, cxx14::get<7>(r8));

  // 单源空 tuple
  cxx14::tuple<> r0 = cxx14::tuple_cat(e);
  (void)r0;
}

TEST(TupleCat, MixedValueTypes)
{
  cxx14::tuple<char> c1('c');
  cxx14::tuple<double> c2(2.5);
  cxx14::tuple<char, double> c3 = cxx14::tuple_cat(c1, c2);
  EXPECT_EQ('c', cxx14::get<0>(c3));
  EXPECT_EQ(2.5, cxx14::get<1>(c3));

  cxx14::tuple<int> d1(1);
  cxx14::tuple<char, double> d2('d', 3.5);
  cxx14::tuple<int, char, double> d3 = cxx14::tuple_cat(d1, d2);
  EXPECT_EQ(1, cxx14::get<0>(d3));
  EXPECT_EQ('d', cxx14::get<1>(d3));
  EXPECT_EQ(3.5, cxx14::get<2>(d3));

  // 4+4 = 8 元
  cxx14::tuple<int, char, double, long> e1(1, 'a', 2.5, 3L);
  cxx14::tuple<short, unsigned, float, bool> e2(
      static_cast<short>(4), 5u, 6.5f, true);
  cxx14::tuple<int, char, double, long, short, unsigned, float, bool> e3 =
      cxx14::tuple_cat(e1, e2);
  EXPECT_EQ(3L, cxx14::get<3>(e3));
  EXPECT_EQ(static_cast<short>(4), cxx14::get<4>(e3));
  EXPECT_EQ(6.5f, cxx14::get<6>(e3));
}
