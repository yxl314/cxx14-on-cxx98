// ===========================================================================
// tuple_converting_ctor_test.cpp —— 转换构造回归（task-39 / 狩猎 T-01~T-03）
//
// 缺陷（`_hunt/tuple-findings.md`，P2）：
//   T-01 1 元 tuple<T> 的转换拷贝构造恒 explicit → `tuple<long> t =
//        make_tuple(1);` 等合法 C++14 拷贝初始化编译失败（std 通过）。
//   T-02 pair → tuple 的转换构造恒 explicit → `tuple<int,double> t =
//        make_pair(1,2.5);` 编译失败。
//   T-03 make_tuple 未按 C++14 [tuple.creation]/1 解包 reference_wrapper →
//        make_tuple(ref(x)) 的类型是 tuple<reference_wrapper<int>> 而非
//        tuple<int&>，`tuple<int&> t = make_tuple(ref(x));` 编译失败。
//
// 修复：转换构造（tuple→tuple 1~8 元、pair→tuple，含 tag 载体形态）去
// explicit（C++98 无条件 explicit 的近似；元素可隐式转换的形态与 std 等价）；
// detail::__decay_and_strip 增加 reference_wrapper<X> → X& 特化。
// ===========================================================================
#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <cstddef>

// MSVC 无 GNU `__typeof__`；本测试在 MSVC 上按 /std:c++14 编译（顶层
// CMakeLists 统一追加），用 `decltype` 等价表达；GCC/Clang 的 C++98 构建
// 保持 `__typeof__`（其余平台口径不变，零回归面）。
#if defined(_MSC_VER)
# define CXX14_TEST_TYPEOF(x) decltype(x)
#else
# define CXX14_TEST_TYPEOF(x) __typeof__(x)
#endif

namespace
{

template <class A, class B>
struct same
{
  static const int value = 0;
};
template <class A>
struct same<A, A>
{
  static const int value = 1;
};

// EXPECT_EQ 取常量的 const& → 需 out-of-line 定义避免 ODR 未定义引用
template <class A, class B>
const int same<A, B>::value;
template <class A>
const int same<A, A>::value;

}  // namespace

// ---------------------------------------------------------------------------
// T-01：1~8 元转换拷贝初始化（元素类型不同、可隐式转换）
// ---------------------------------------------------------------------------
TEST(TupleConvertingCtor, CopyInitializationArities)
{
  cxx14::tuple<long> t1 = cxx14::make_tuple(1);
  cxx14::tuple<long, float> t2 = cxx14::make_tuple(1, 2.5);
  cxx14::tuple<long, long, long> t3 = cxx14::make_tuple(1, 2, 3);
  cxx14::tuple<long, long, long, long> t4 = cxx14::make_tuple(1, 2, 3, 4);
  cxx14::tuple<long, long, long, long, long> t5 =
      cxx14::make_tuple(1, 2, 3, 4, 5);
  cxx14::tuple<long, long, long, long, long, long> t6 =
      cxx14::make_tuple(1, 2, 3, 4, 5, 6);
  cxx14::tuple<long, long, long, long, long, long, long> t7 =
      cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7);
  cxx14::tuple<long, long, long, long, long, long, long, long> t8 =
      cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8);

  EXPECT_EQ(1L, cxx14::get<0>(t1));
  EXPECT_EQ(1L, cxx14::get<0>(t2));
  EXPECT_DOUBLE_EQ(2.5, (double)cxx14::get<1>(t2));
  EXPECT_EQ(3L, cxx14::get<2>(t3));
  EXPECT_EQ(4L, cxx14::get<3>(t4));
  EXPECT_EQ(5L, cxx14::get<4>(t5));
  EXPECT_EQ(6L, cxx14::get<5>(t6));
  EXPECT_EQ(7L, cxx14::get<6>(t7));
  EXPECT_EQ(8L, cxx14::get<7>(t8));
}

TEST(TupleConvertingCtor, DirectInitializationStillWorks)
{
  cxx14::tuple<long, float> t(cxx14::make_tuple(1, 2.5));
  EXPECT_EQ(1L, cxx14::get<0>(t));
  EXPECT_DOUBLE_EQ(2.5, (double)cxx14::get<1>(t));
}

TEST(TupleConvertingCtor, TagMoveCopyInitialization)
{
  // 转换移动构造（tag 载体）同样去 explicit：源被搬空、目标值正确。
  cxx14::tuple<int> src(7);
  cxx14::tuple<long> dst = cxx14::move(src);
  EXPECT_EQ(7L, cxx14::get<0>(dst));

  int x = 9;
  cxx14::tuple<int, int> s2(1, x);
  cxx14::tuple<long, long> t = cxx14::move(s2);
  EXPECT_EQ(1L, cxx14::get<0>(t));
  EXPECT_EQ(9L, cxx14::get<1>(t));
}

TEST(TupleConvertingCtor, ConvertingAssignmentUnaffected)
{
  cxx14::tuple<int, double> a(1, 2.5);
  cxx14::tuple<long, float> b(0, 0.0f);
  b = a;
  EXPECT_EQ(1L, cxx14::get<0>(b));
  EXPECT_DOUBLE_EQ(2.5, (double)cxx14::get<1>(b));
}

// ---------------------------------------------------------------------------
// T-02：pair → tuple 转换初始化
// ---------------------------------------------------------------------------
TEST(TupleConvertingCtor, PairCopyInitialization)
{
  cxx14::tuple<int, double> t = cxx14::make_pair(1, 2.5);
  EXPECT_EQ(1, cxx14::get<0>(t));
  EXPECT_DOUBLE_EQ(2.5, cxx14::get<1>(t));

  cxx14::pair<int, double> p(3, 4.5);
  cxx14::tuple<long, float> u = p;  // 左值 pair 拷贝初始化
  EXPECT_EQ(3L, cxx14::get<0>(u));
  EXPECT_DOUBLE_EQ(4.5, (double)cxx14::get<1>(u));
}

TEST(TupleConvertingCtor, PairTagMoveCopyInitialization)
{
  int a = 5;
  double b = 6.5;
  cxx14::pair<int, double> p(a, b);
  cxx14::tuple<long, float> t = cxx14::move(p);
  EXPECT_EQ(5L, cxx14::get<0>(t));
  EXPECT_DOUBLE_EQ(6.5, (double)cxx14::get<1>(t));
}

// ---------------------------------------------------------------------------
// T-03：make_tuple 解包 reference_wrapper（[tuple.creation]/1）
// ---------------------------------------------------------------------------
TEST(TupleMakeDecay, ReferenceWrapperUnwrapped)
{
  int x = 7;
  typedef cxx14::tuple<cxx14::reference_wrapper<int> > Raw;
  (void)sizeof(Raw);

  // 类型：make_tuple(ref(x)) 的元素类型必须是 int&（而非 reference_wrapper<int>）
  EXPECT_EQ(1, (same<CXX14_TEST_TYPEOF(cxx14::make_tuple(cxx14::ref(x))),
                    cxx14::tuple<int &> >::value));

  cxx14::tuple<int &> t = cxx14::make_tuple(cxx14::ref(x));
  cxx14::get<0>(t) = 9;  // 写穿原对象
  EXPECT_EQ(9, x);
  EXPECT_EQ(&x, &cxx14::get<0>(t));
}

TEST(TupleMakeDecay, ConstReferenceWrapperUnwrapped)
{
  const int cx = 4;
  EXPECT_EQ(1, (same<CXX14_TEST_TYPEOF(cxx14::make_tuple(cxx14::cref(cx))),
                    cxx14::tuple<const int &> >::value));
  cxx14::tuple<const int &> t = cxx14::make_tuple(cxx14::cref(cx));
  EXPECT_EQ(4, cxx14::get<0>(t));
  EXPECT_EQ(&cx, &cxx14::get<0>(t));
}

TEST(TupleMakeDecay, ValueDecayUnaffected)
{
  // 其余 decay 规则不受 T-03 修复影响
  int x = 5;
  EXPECT_EQ(1, (same<CXX14_TEST_TYPEOF(cxx14::make_tuple(x)),
                          cxx14::tuple<int> >::value));
  EXPECT_EQ(1, (same<CXX14_TEST_TYPEOF(cxx14::make_tuple(cxx14::move(x))),
                          cxx14::tuple<int> >::value));
  EXPECT_EQ(1, (same<CXX14_TEST_TYPEOF(cxx14::make_tuple("abc")),
                          cxx14::tuple<const char *> >::value));
}
