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

/* 本 TU 刻意用 C++11 的匿名 variadic 宏实现 0~8 元矩阵（C++98 无变参模板，
   这是测试设施不是库 API）；-pedantic 下 GCC 报匿名变参宏/C++20 扩展告警，
   定点豁免并注明理由（同仓库其它测试的既有做法）。 */
#if defined(__GNUC__) && !defined(__clang__)
# pragma GCC diagnostic ignored "-Wvariadic-macros"
# if __GNUC__ >= 11
#  pragma GCC diagnostic ignored "-Wc++20-extensions"
# endif
#elif defined(__clang__)
# pragma clang diagnostic ignored "-Wvariadic-macros"
# if defined(__clang_major__) && __clang_major__ >= 10
#  pragma clang diagnostic ignored "-Wc++20-extensions"
# endif
#endif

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
/* 0 元档单独一条无变参宏：C++98 -pedantic 对"空可变实参"给
 * "empty macro arguments / ISO C99 requires rest arguments"（gcc4.4 无法用
 * -Wno-* 关闭），改为不触发该语法（语义与 CHECK_APPLY(0,0) 相同）。 */
#define CHECK_APPLY0(EXPECTED)                                                 \
  do                                                                           \
    {                                                                          \
      typedef ::cxx14::variadic::construct<vtest::variadic_target,             \
                                           ::cxx14::null_type> ctor;           \
      const int __before = vtest::variadic_target::ctor_calls;                 \
      vtest::variadic_target *__p = ctor::apply();                             \
      ASSERT_TRUE(__p != 0);                                                   \
      EXPECT_EQ(0, __p->arity);                                                \
      EXPECT_EQ(EXPECTED, __p->sum);                                           \
      EXPECT_EQ(__before + 1, vtest::variadic_target::ctor_calls);             \
      delete __p;                                                              \
    }                                                                          \
  while (0)

#define CHECK_APPLY(N, EXPECTED, ...)                                          \
  do                                                                           \
    {                                                                          \
      typedef vtest::all_ints<N>::type tl;                            \
      typedef ::cxx14::variadic::construct<vtest::variadic_target, tl> ctor;   \
      const int __before = vtest::variadic_target::ctor_calls;                 \
      vtest::variadic_target *__p = ctor::apply(__VA_ARGS__);                  \
      ASSERT_TRUE(__p != 0);                                                   \
      EXPECT_EQ(N, __p->arity);                                                \
      EXPECT_EQ(EXPECTED, __p->sum);                                           \
      EXPECT_EQ(__before + 1, vtest::variadic_target::ctor_calls);             \
      delete __p;                                                              \
    }                                                                          \
  while (0)

#define CHECK_IN_PLACE0()                                                     \
  do                                                                           \
    {                                                                          \
      typedef ::cxx14::variadic::construct<vtest::variadic_target,             \
                                           ::cxx14::null_type> ctor;           \
      vtest::storage<vtest::variadic_target> __store;                          \
      vtest::variadic_target *__p = ctor::in_place(&__store);                  \
      ASSERT_TRUE(__p != 0);                                                   \
      EXPECT_EQ(static_cast<void *>(&__store), static_cast<void *>(__p));      \
      EXPECT_EQ(0, __p->arity);                                                \
      EXPECT_EQ(0, __p->sum);                                                  \
      __p->~variadic_target();                                                 \
    }                                                                          \
  while (0)

#define CHECK_IN_PLACE(N, EXPECTED, ...)                                       \
  do                                                                           \
    {                                                                          \
      typedef vtest::all_ints<N>::type tl;                            \
      typedef ::cxx14::variadic::construct<vtest::variadic_target, tl> ctor;   \
      vtest::storage<vtest::variadic_target> __store;                          \
      vtest::variadic_target *__p = ctor::in_place(&__store, __VA_ARGS__);     \
      ASSERT_TRUE(__p != 0);                                                   \
      EXPECT_EQ(static_cast<void *>(&__store), static_cast<void *>(__p));      \
      EXPECT_EQ(N, __p->arity);                                                \
      EXPECT_EQ(EXPECTED, __p->sum);                                           \
      __p->~variadic_target();                                                 \
    }                                                                          \
  while (0)

} // namespace

// ---------------------------------------------------------------------------
// 0~8 元 apply / in_place 矩阵
// ---------------------------------------------------------------------------
TEST(VariadicConstruct, ArityMatrixApply)
{
  CHECK_APPLY0(0);
  CHECK_APPLY(1, 1, 1);
  CHECK_APPLY(2, 3, 1, 2);
  CHECK_APPLY(3, 6, 1, 2, 3);
  CHECK_APPLY(4, 10, 1, 2, 3, 4);
  CHECK_APPLY(5, 15, 1, 2, 3, 4, 5);
  CHECK_APPLY(6, 21, 1, 2, 3, 4, 5, 6);
  CHECK_APPLY(7, 28, 1, 2, 3, 4, 5, 6, 7);
  CHECK_APPLY(8, 36, 1, 2, 3, 4, 5, 6, 7, 8);
}

TEST(VariadicConstruct, ArityMatrixInPlace)
{
  CHECK_IN_PLACE0();
  CHECK_IN_PLACE(1, 1, 1);
  CHECK_IN_PLACE(2, 3, 1, 2);
  CHECK_IN_PLACE(3, 6, 1, 2, 3);
  CHECK_IN_PLACE(4, 10, 1, 2, 3, 4);
  CHECK_IN_PLACE(5, 15, 1, 2, 3, 4, 5);
  CHECK_IN_PLACE(6, 21, 1, 2, 3, 4, 5, 6);
  CHECK_IN_PLACE(7, 28, 1, 2, 3, 4, 5, 6, 7);
  CHECK_IN_PLACE(8, 36, 1, 2, 3, 4, 5, 6, 7, 8);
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
#define CHECK_THROW_ARITY(N, ...)                                            \
  do                                                                          \
    {                                                                         \
      typedef vtest::all_ints<N>::type tl;                           \
      typedef ::cxx14::variadic::construct<vtest::throwing_by_arity, tl> ctor;\
      vtest::throwing_by_arity::should_throw = true;                          \
      bool __caught = false;                                                  \
      try                                                                     \
        {                                                                     \
          (void)ctor::apply(__VA_ARGS__);                                     \
        }                                                                     \
      catch (int __e)                                                         \
        {                                                                     \
          __caught = (__e == 7);                                              \
        }                                                                     \
      vtest::throwing_by_arity::should_throw = false;                         \
      EXPECT_TRUE(__caught);                                                  \
    }                                                                         \
  while (0)

TEST(VariadicConstruct, ArityExceptionPropagates)
{
  CHECK_THROW_ARITY(1, 1);
  CHECK_THROW_ARITY(2, 1, 2);
  CHECK_THROW_ARITY(3, 1, 2, 3);
  CHECK_THROW_ARITY(4, 1, 2, 3, 4);
  CHECK_THROW_ARITY(5, 1, 2, 3, 4, 5);
  CHECK_THROW_ARITY(6, 1, 2, 3, 4, 5, 6);
  CHECK_THROW_ARITY(7, 1, 2, 3, 4, 5, 6, 7);
  CHECK_THROW_ARITY(8, 1, 2, 3, 4, 5, 6, 7, 8);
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
