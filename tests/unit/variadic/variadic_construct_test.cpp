// ===========================================================================
// tests/unit/variadic/variadic_construct_test.cpp
//
// 契约簇：variadic::construct<T, TL>（[temp.variadic] 14.5.3 的 C++98 编码 +
// 本库 scoped 承诺，见 variadic.hpp §4）：
//   * 0~8 元固定分派：apply 返回 new T(args...) 的结果，逐档值正确；
//   * 元数据类型：value_type / typelist_type / arity / param1..paramN；
//   * in_place(storage, ...)：在给定原始内存 placement new，返回 storage 地址，
//     不额外分配；0~8 元逐档；
//   * 0 元 = new T()（值初始化/默认构造），N 元最多 8；
//   * 类型表元数与实参数必须一致（不一致由重载决议/无匹配特化拒绝，负向固化）。
// ===========================================================================

#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>

#include "variadic_test_util.hpp"

int vtest::variadic_target::ctor_calls = 0;

bool vtest::throwing_ctor::should_throw = false;
bool vtest::throwing_by_arity::should_throw = false;
namespace
{

typedef ::cxx14::null_type null_type;

// 逐档 apply：一条宏 = 一个元数，调用点只写本档实参（避免模板 switch 把
// 所有档位都实例化到每个元数上）。
/* 固定元数宏族（V-01 修复）：不再定义任何匿名变参宏，也不使用空 __VA_ARGS__。
   宏的公共体通过 CALL 参数接收“已展开的调用表达式”，因此宏本身全部是固定元数
   定义；-std=c++98 -Wall -Wextra -pedantic 下 GCC 4.4~15 / clang 全档 0 告警，
   不再需要任何 -Wvariadic-macros/-Wpedantic pragma 豁免。 */
#define CHECK_APPLY_IMPL(N, EXPECTED, CALL)                                    \
  do                                                                           \
    {                                                                          \
      typedef vtest::all_ints<N>::type tl;                                     \
      typedef ::cxx14::variadic::construct<vtest::variadic_target, tl> ctor;   \
      const int __before = vtest::variadic_target::ctor_calls;                 \
      vtest::variadic_target *__p = CALL;                                      \
      ASSERT_TRUE(__p != 0);                                                   \
      EXPECT_EQ(N, __p->arity);                                                \
      EXPECT_EQ(EXPECTED, __p->sum);                                           \
      EXPECT_EQ(__before + 1, vtest::variadic_target::ctor_calls);             \
      delete __p;                                                              \
    }                                                                          \
  while (0)

#define CHECK_APPLY_0() CHECK_APPLY_IMPL(0, 0, ctor::apply())
#define CHECK_APPLY_1(a1) CHECK_APPLY_IMPL(1, a1, ctor::apply(a1))
#define CHECK_APPLY_2(a1, a2) CHECK_APPLY_IMPL(2, ((a1) + (a2)), ctor::apply(a1, a2))
#define CHECK_APPLY_3(a1, a2, a3) CHECK_APPLY_IMPL(3, ((a1) + (a2) + (a3)), ctor::apply(a1, a2, a3))
#define CHECK_APPLY_4(a1, a2, a3, a4) CHECK_APPLY_IMPL(4, ((a1) + (a2) + (a3) + (a4)), ctor::apply(a1, a2, a3, a4))
#define CHECK_APPLY_5(a1, a2, a3, a4, a5) CHECK_APPLY_IMPL(5, ((a1) + (a2) + (a3) + (a4) + (a5)), ctor::apply(a1, a2, a3, a4, a5))
#define CHECK_APPLY_6(a1, a2, a3, a4, a5, a6) CHECK_APPLY_IMPL(6, ((a1) + (a2) + (a3) + (a4) + (a5) + (a6)), ctor::apply(a1, a2, a3, a4, a5, a6))
#define CHECK_APPLY_7(a1, a2, a3, a4, a5, a6, a7) CHECK_APPLY_IMPL(7, ((a1) + (a2) + (a3) + (a4) + (a5) + (a6) + (a7)), ctor::apply(a1, a2, a3, a4, a5, a6, a7))
#define CHECK_APPLY_8(a1, a2, a3, a4, a5, a6, a7, a8) CHECK_APPLY_IMPL(8, ((a1) + (a2) + (a3) + (a4) + (a5) + (a6) + (a7) + (a8)), ctor::apply(a1, a2, a3, a4, a5, a6, a7, a8))

#define CHECK_IN_PLACE_IMPL(N, EXPECTED, CALL)                                 \
  do                                                                           \
    {                                                                          \
      typedef vtest::all_ints<N>::type tl;                                     \
      typedef ::cxx14::variadic::construct<vtest::variadic_target, tl> ctor;   \
      vtest::storage<vtest::variadic_target> __store;                          \
      vtest::variadic_target *__p = CALL;                                      \
      ASSERT_TRUE(__p != 0);                                                   \
      EXPECT_EQ(static_cast<void *>(&__store), static_cast<void *>(__p));      \
      EXPECT_EQ(N, __p->arity);                                                \
      EXPECT_EQ(EXPECTED, __p->sum);                                           \
      __p->~variadic_target();                                                 \
    }                                                                          \
  while (0)

#define CHECK_IN_PLACE_0() CHECK_IN_PLACE_IMPL(0, 0, ctor::in_place(&__store))
#define CHECK_IN_PLACE_1(a1) CHECK_IN_PLACE_IMPL(1, a1, ctor::in_place(&__store, a1))
#define CHECK_IN_PLACE_2(a1, a2) CHECK_IN_PLACE_IMPL(2, ((a1) + (a2)), ctor::in_place(&__store, a1, a2))
#define CHECK_IN_PLACE_3(a1, a2, a3) CHECK_IN_PLACE_IMPL(3, ((a1) + (a2) + (a3)), ctor::in_place(&__store, a1, a2, a3))
#define CHECK_IN_PLACE_4(a1, a2, a3, a4) CHECK_IN_PLACE_IMPL(4, ((a1) + (a2) + (a3) + (a4)), ctor::in_place(&__store, a1, a2, a3, a4))
#define CHECK_IN_PLACE_5(a1, a2, a3, a4, a5) CHECK_IN_PLACE_IMPL(5, ((a1) + (a2) + (a3) + (a4) + (a5)), ctor::in_place(&__store, a1, a2, a3, a4, a5))
#define CHECK_IN_PLACE_6(a1, a2, a3, a4, a5, a6) CHECK_IN_PLACE_IMPL(6, ((a1) + (a2) + (a3) + (a4) + (a5) + (a6)), ctor::in_place(&__store, a1, a2, a3, a4, a5, a6))
#define CHECK_IN_PLACE_7(a1, a2, a3, a4, a5, a6, a7) CHECK_IN_PLACE_IMPL(7, ((a1) + (a2) + (a3) + (a4) + (a5) + (a6) + (a7)), ctor::in_place(&__store, a1, a2, a3, a4, a5, a6, a7))
#define CHECK_IN_PLACE_8(a1, a2, a3, a4, a5, a6, a7, a8) CHECK_IN_PLACE_IMPL(8, ((a1) + (a2) + (a3) + (a4) + (a5) + (a6) + (a7) + (a8)), ctor::in_place(&__store, a1, a2, a3, a4, a5, a6, a7, a8))

} // namespace

// ---------------------------------------------------------------------------
// 0~8 元 apply / in_place 矩阵
// ---------------------------------------------------------------------------
TEST(VariadicConstruct, ArityMatrixApply)
{
  CHECK_APPLY_0();
  CHECK_APPLY_1(1);
  CHECK_APPLY_2(1, 2);
  CHECK_APPLY_3(1, 2, 3);
  CHECK_APPLY_4(1, 2, 3, 4);
  CHECK_APPLY_5(1, 2, 3, 4, 5);
  CHECK_APPLY_6(1, 2, 3, 4, 5, 6);
  CHECK_APPLY_7(1, 2, 3, 4, 5, 6, 7);
  CHECK_APPLY_8(1, 2, 3, 4, 5, 6, 7, 8);
}

TEST(VariadicConstruct, ArityMatrixInPlace)
{
  CHECK_IN_PLACE_0();
  CHECK_IN_PLACE_1(1);
  CHECK_IN_PLACE_2(1, 2);
  CHECK_IN_PLACE_3(1, 2, 3);
  CHECK_IN_PLACE_4(1, 2, 3, 4);
  CHECK_IN_PLACE_5(1, 2, 3, 4, 5);
  CHECK_IN_PLACE_6(1, 2, 3, 4, 5, 6);
  CHECK_IN_PLACE_7(1, 2, 3, 4, 5, 6, 7);
  CHECK_IN_PLACE_8(1, 2, 3, 4, 5, 6, 7, 8);
}

// ---------------------------------------------------------------------------
// 元数据类型（value_type / typelist_type / arity / paramN）
// ---------------------------------------------------------------------------
TEST(VariadicConstruct, MetaTypes)
{
  typedef vtest::all_ints<3>::type tl3;
  typedef ::cxx14::variadic::construct<vtest::variadic_target, tl3> c3;
  EXPECT_TRUE((vtest::same<c3::value_type, vtest::variadic_target>::value));
  EXPECT_TRUE((vtest::same<c3::typelist_type, tl3>::value));
  EXPECT_EQ(3, (int)c3::arity);

  typedef ::cxx14::variadic::construct<vtest::variadic_target, null_type> c0;
  EXPECT_TRUE((vtest::same<c0::value_type, vtest::variadic_target>::value));
  EXPECT_TRUE((vtest::same<c0::typelist_type, null_type>::value));
  EXPECT_EQ(0, (int)c0::arity);

  typedef ::cxx14::variadic::construct<vtest::variadic_target,
                                       vtest::all_ints<8>::type> c8;
  EXPECT_EQ(8, (int)c8::arity);

  // paramN 类型：值元素 → const A&（引用/函数/数组另有特化，见 forward 测试）
  typedef c3::param1 p1;
  typedef c3::param2 p2;
  typedef c3::param3 p3;
  EXPECT_TRUE((vtest::same<p1, const int &>::value));
  EXPECT_TRUE((vtest::same<p2, const int &>::value));
  EXPECT_TRUE((vtest::same<p3, const int &>::value));
}

// ---------------------------------------------------------------------------
// 混合类型与 0 元默认构造
// ---------------------------------------------------------------------------
TEST(VariadicConstruct, MixedAndZero)
{
  typedef CXX14_TYPELIST(int, char, const char *, bool) tl4;
  vtest::mixed_target *__p =
      ::cxx14::variadic::construct<vtest::mixed_target, tl4>::apply(7, 'x', "hi",
                                                                    true);
  ASSERT_TRUE(__p != 0);
  EXPECT_EQ(7, __p->i);
  EXPECT_EQ('x', __p->c);
  EXPECT_STREQ("hi", __p->s);
  EXPECT_TRUE(__p->f);
  delete __p;

  // 0 元：new T()（默认构造，ctor 计数 +1）
  int __before = vtest::variadic_target::ctor_calls;
  vtest::variadic_target *__z =
      ::cxx14::variadic::construct<vtest::variadic_target, null_type>::apply();
  EXPECT_EQ(0, __z->arity);
  EXPECT_EQ(0, __z->sum);
  EXPECT_EQ(__before + 1, vtest::variadic_target::ctor_calls);
  delete __z;
}

// ---------------------------------------------------------------------------
// 堆分配失败/异常：operator new 抛异常时 construct::apply 透传
// ---------------------------------------------------------------------------
/* 固定元数异常透传宏（V-01）：arity 1..8 每档一条，无变参宏/空实参。 */
#define CHECK_THROW_IMPL(N, CALL)                                              \
  do                                                                           \
    {                                                                          \
      typedef vtest::all_ints<N>::type tl;                                     \
      typedef ::cxx14::variadic::construct<vtest::throwing_by_arity, tl> ctor; \
      vtest::throwing_by_arity::should_throw = true;                           \
      bool __caught = false;                                                   \
      try                                                                      \
        {                                                                      \
          (void)CALL;                                                          \
        }                                                                      \
      catch (int __e)                                                          \
        {                                                                      \
          __caught = (__e == 7);                                               \
        }                                                                      \
      vtest::throwing_by_arity::should_throw = false;                          \
      EXPECT_TRUE(__caught);                                                   \
    }                                                                          \
  while (0)

#define CHECK_THROW_1(a1) CHECK_THROW_IMPL(1, ctor::apply(a1))
#define CHECK_THROW_2(a1, a2) CHECK_THROW_IMPL(2, ctor::apply(a1, a2))
#define CHECK_THROW_3(a1, a2, a3) CHECK_THROW_IMPL(3, ctor::apply(a1, a2, a3))
#define CHECK_THROW_4(a1, a2, a3, a4) CHECK_THROW_IMPL(4, ctor::apply(a1, a2, a3, a4))
#define CHECK_THROW_5(a1, a2, a3, a4, a5) CHECK_THROW_IMPL(5, ctor::apply(a1, a2, a3, a4, a5))
#define CHECK_THROW_6(a1, a2, a3, a4, a5, a6) CHECK_THROW_IMPL(6, ctor::apply(a1, a2, a3, a4, a5, a6))
#define CHECK_THROW_7(a1, a2, a3, a4, a5, a6, a7) CHECK_THROW_IMPL(7, ctor::apply(a1, a2, a3, a4, a5, a6, a7))
#define CHECK_THROW_8(a1, a2, a3, a4, a5, a6, a7, a8) CHECK_THROW_IMPL(8, ctor::apply(a1, a2, a3, a4, a5, a6, a7, a8))

/* 9 元实参必须被拒绝（元数上限 8 的诚实不可用边界）：用 SFINAE 探测
   construct<..., 8 元表>::apply 是否存在 9 元重载，断言不存在。 */
template<typename _Ctor>
struct has_nine_arg_apply
{
  template<typename _U>
  static char test(char (*)[sizeof(_U::apply(1, 1, 1, 1, 1, 1, 1, 1, 1))]);
  template<typename _U>
  static char (&test(...))[2];
  enum { value = sizeof(test<_Ctor>(0)) == 1 };
};

#define CHECK_THROW_9(a1, a2, a3, a4, a5, a6, a7, a8, a9)                     \
  do                                                                           \
    {                                                                          \
      (void)0; /* 参数仅为与调用点写法对齐，避免变参宏 */                      \
      typedef vtest::all_ints<8>::type tl;                                     \
      typedef ::cxx14::variadic::construct<vtest::throwing_by_arity, tl> ctor; \
      EXPECT_EQ(0, static_cast<int>(has_nine_arg_apply<ctor>::value));  \
    }                                                                          \
  while (0)

TEST(VariadicConstruct, ArityExceptionPropagates)
{
  CHECK_THROW_1(1);
  CHECK_THROW_2(1, 2);
  CHECK_THROW_3(1, 2, 3);
  CHECK_THROW_4(1, 2, 3, 4);
  CHECK_THROW_5(1, 2, 3, 4, 5);
  CHECK_THROW_6(1, 2, 3, 4, 5, 6);
  CHECK_THROW_7(1, 2, 3, 4, 5, 6, 7);
  CHECK_THROW_8(1, 2, 3, 4, 5, 6, 7, 8);
}

TEST(VariadicConstruct, CtorExceptionPropagates)
{
  vtest::throwing_ctor::should_throw = true;
  bool __caught = false;
  try
    {
      (void)::cxx14::variadic::construct<vtest::throwing_ctor, null_type>::apply();
    }
  catch (int __e)
    {
      __caught = (__e == 42);
    }
  vtest::throwing_ctor::should_throw = false;
  EXPECT_TRUE(__caught);
}

// ---------------------------------------------------------------------------
// V-02 回归：in_place 存储的超对齐（long double，x86-64 alignof=16；
// 修复前 vtest::storage<T> union 最大对齐 8 → placement new 未对齐 UB）。
// ---------------------------------------------------------------------------
#if defined(_MSC_VER)
# define VTEST_ALIGNOF(T) __alignof(T)
#else
# define VTEST_ALIGNOF(T) __alignof__(T)
#endif

TEST(VariadicConstruct, InPlaceLongDoubleAlignment)
{
  typedef CXX14_TYPELIST(long double) tl_ld;
  typedef ::cxx14::variadic::construct<long double, tl_ld> ctor_ld;

  vtest::storage<long double> *__st =
      new vtest::storage<long double>();
  long double *__p = ctor_ld::in_place(__st, 2.5L);
  ASSERT_TRUE(__p != 0);
  EXPECT_EQ(2.5L, *__p);
  EXPECT_EQ(0u, static_cast<unsigned long>(
                    reinterpret_cast<std::size_t>(__p)
                    % static_cast<std::size_t>(VTEST_ALIGNOF(long double))));
  EXPECT_TRUE(sizeof(vtest::storage<long double>) >= sizeof(long double));
  EXPECT_TRUE(VTEST_ALIGNOF(vtest::storage<long double>)
              >= VTEST_ALIGNOF(long double));
  /* long double 为标量，placement new 后无需显式析构。 */
  delete __st;
}

TEST(VariadicConstruct, NineArgumentsRejected)
{
  CHECK_THROW_9(1, 2, 3, 4, 5, 6, 7, 8, 9);
}
