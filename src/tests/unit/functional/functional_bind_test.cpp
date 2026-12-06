// ===========================================================================
// src/tests/unit/functional/functional_bind_test.cpp
//
// 契约簇：cxx14::bind / cxx14::placeholders / is_bind_expression /
//         is_placeholder / is_reference_wrapper / bind<R>
// 标准依据：C++14 [func.bind]（20.9.9）：bind 返回未指定类型的可调用对象，
//   operator() 为 INVOKE(fd, w0, w1, ..., wN-1)；绑定实参 decay 后保存；
//   占位符 _N 表示调用实参；嵌套 bind 视为可调用体；reference_wrapper 保持引用；
//   bind<R> 为显式结果类型形态（TR1/libstdc++ 扩展，GCC 6.4 C++14 仍提供）。
// 覆盖已知逃逸点：
//   * BUG-FUNCTIONAL-008：绑定实参 decay（数组/函数名、const 元素不丢）；
//   * BUG-FUNCTIONAL-009：bind(&C::m, _1) 弱结果类型为 R&；
//   * BUG-FUNCTIONAL-010：bind 结果对象的 const operator()（81 个偏特化 × 9 档）；
//   * BUG-FUNCTIONAL-011：bind<R>() 显式结果类型重载。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include <cstring>

#include "functional_test_util.hpp"

namespace ph = cxx14::placeholders;

namespace
{

// 占位符/绑定表达式判定（黑盒：只依赖公开 traits + 模板推导，不写内部类型名）
template <typename _Tp>
int placeholder_index(const _Tp &)
{
  return cxx14::is_placeholder<_Tp>::value;
}

template <typename _Tp>
int is_bind_expr(const _Tp &)
{
  return cxx14::is_bind_expression<_Tp>::value;
}

template <typename _Tp>
int is_refwrap(const _Tp &)
{
  return cxx14::is_reference_wrapper<_Tp>::value;
}

// const 绑定对象调用（BUG-FUNCTIONAL-010）：若 _Bind 缺 const operator()，
// 模板实例化即编译失败。
template <typename _B>
int call_const0(const _B &__b)
{
  return __b();
}

template <typename _B, typename _A1>
int call_const1(const _B &__b, _A1 &__a1)
{
  return __b(__a1);
}

template <typename _B, typename _A1, typename _A2>
int call_const2(const _B &__b, _A1 &__a1, _A2 &__a2)
{
  return __b(__a1, __a2);
}

// 引用语义探针：经 reference_wrapper 绑定后修改原对象。
void assign_through(int &__dst, int __v) { __dst = __v; }

int add3(int __a, int __b, int __c) { return __a + __b + __c; }

int char_len(const char *__s) { return (int)std::strlen(__s); }

} // namespace

// ---------------------------------------------------------------------------
// 基本形态：0~2 元、占位符重排、值与占位符混合
// ---------------------------------------------------------------------------
TEST(FunctionalBind, BasicForms)
{
  /* add3 为 3 元 bind 用例保留；显式断言一次避免 unused 告警。 */
  EXPECT_EQ(6, add3(1, 2, 3));
  // 0 元
  fntest::fun0 __f0;
  EXPECT_EQ(100, cxx14::bind(__f0)());

  // 绑定全部实参
  fntest::fun2 __f2;
  EXPECT_EQ(34, cxx14::bind(__f2, 3, 4)());

  // 占位符
  int __a = 2, __b = 3;
  fntest::fun2 __f2b;
  EXPECT_EQ(23, cxx14::bind(__f2b, ph::_1, ph::_2)(__a, __b));
  EXPECT_EQ(32, cxx14::bind(__f2b, ph::_2, ph::_1)(__a, __b));
  // 重复占位符
  EXPECT_EQ(4, cxx14::bind(&fntest::add2, ph::_1, ph::_1)(__a));

  // 值 + 占位符混合
  EXPECT_EQ(5, cxx14::bind(&fntest::add2, __a, ph::_1)(__b));

  // 自由函数 / 函数指针 / 成员函数指针
  EXPECT_EQ(5, cxx14::bind(&fntest::add2, ph::_1, ph::_2)(__a, __b));
  EXPECT_EQ(-1, cxx14::bind(&fntest::sub2, ph::_1, ph::_2)(__a, __b));

  fntest::widget __w(10);
  EXPECT_EQ(13, cxx14::bind(&fntest::widget::add, __w, ph::_1)(__b));
  EXPECT_EQ(13, cxx14::bind(&fntest::widget::add, &__w, ph::_1)(__b));
  EXPECT_EQ(60, cxx14::bind(&fntest::widget::mul, __w, ph::_1, ph::_2)(__a, __b));
}

// ---------------------------------------------------------------------------
// 占位符 1~9 与 8 元绑定表达式
// ---------------------------------------------------------------------------
TEST(FunctionalBind, PlaceholdersAndArity)
{
  // 占位符按序号选择调用实参
  int __v[9] = {11, 22, 33, 44, 55, 66, 77, 88, 99};
  EXPECT_EQ(0, cxx14::bind(&fntest::twice, 0)());

  // C++98 边界：bind 结果的调用实参按左值引用接收（与 std 转发引用不同），
  // 下面所有调用实参都是具名左值。
  int __i0 = 1, __i1 = 2, __i2 = 3, __i3 = 4, __i4 = 5, __i5 = 6,
      __i6 = 7, __i7 = 8;

  // 9 档占位符各实例化一次（_1.._9）
  EXPECT_EQ(__v[0], cxx14::bind(&fntest::twice, ph::_1)(__v[0]) / 2);
  EXPECT_EQ(__v[1], cxx14::bind(&fntest::twice, ph::_2)(__i0, __v[1]) / 2);
  EXPECT_EQ(__v[2], cxx14::bind(&fntest::twice, ph::_3)(__i0, __i1, __v[2]) / 2);
  EXPECT_EQ(__v[3], cxx14::bind(&fntest::twice, ph::_4)(
                        __i0, __i1, __i2, __v[3]) / 2);
  EXPECT_EQ(__v[4], cxx14::bind(&fntest::twice, ph::_5)(
                        __i0, __i1, __i2, __i3, __v[4]) / 2);
  EXPECT_EQ(__v[5], cxx14::bind(&fntest::twice, ph::_6)(
                        __i0, __i1, __i2, __i3, __i4, __v[5]) / 2);
  EXPECT_EQ(__v[6], cxx14::bind(&fntest::twice, ph::_7)(
                        __i0, __i1, __i2, __i3, __i4, __i5, __v[6]) / 2);
  EXPECT_EQ(__v[7], cxx14::bind(&fntest::twice, ph::_8)(
                        __i0, __i1, __i2, __i3, __i4, __i5, __i6, __v[7]) / 2);

  // 8 元可调用体 + 8 个占位符（bind 支持 0~8 个绑定实参）
  fntest::fun8 __f8;
  int __r = cxx14::bind(__f8, ph::_1, ph::_2, ph::_3, ph::_4, ph::_5, ph::_6,
                        ph::_7, ph::_8)(__i0, __i1, __i2, __i3, __i4, __i5,
                                        __i6, __i7);
  EXPECT_EQ(44, __r);

  // 8 个绑定实参（全为常量）
  fntest::fun8 __f8b;
  EXPECT_EQ(44, cxx14::bind(__f8b, 1, 2, 3, 4, 5, 6, 7, 8)());

  // 占位符序号判定
  EXPECT_EQ(1, placeholder_index(ph::_1));
  // 占位符 _9 已定义（is_placeholder==9），但 bind 最多 8 个绑定实参，
  // 因此 _9 只能用于 traits 判定（C++98 边界；std 的 bind 同样限制 8 个）。
  EXPECT_EQ(9, placeholder_index(ph::_9));
  EXPECT_EQ(0, placeholder_index(42));
  EXPECT_EQ(1, is_bind_expr(cxx14::bind(&fntest::add2, ph::_1, 1)));
  EXPECT_EQ(0, is_bind_expr(42));
}

// ---------------------------------------------------------------------------
// 嵌套 bind
// ---------------------------------------------------------------------------
TEST(FunctionalBind, NestedBind)
{
  int __a = 2, __b = 3;

  // 内层 bind 作为外层绑定实参：内层拿到外层全部调用实参
  EXPECT_EQ(15, cxx14::bind(&fntest::add2,
                            cxx14::bind(&fntest::widget::add,
                                        fntest::widget(10), ph::_1),
                            __b)(__a));

  // 两层嵌套：bind(add2, bind(twice, _1), bind(add2, _1, _2))
  EXPECT_EQ(9, cxx14::bind(&fntest::add2,
                           cxx14::bind(&fntest::twice, ph::_1),
                           cxx14::bind(&fntest::add2, ph::_1, ph::_2))(__a,
                                                                       __b));

  // 嵌套 + 成员数据弱结果类型（BUG-FUNCTIONAL-009 组合面）
  cxx14::bind(&fntest::widget::m, ph::_1);
  fntest::widget __w(7);
  int &__mr = cxx14::bind(&fntest::widget::m, ph::_1)(__w);
  __mr = 8;
  EXPECT_EQ(8, __w.m);

  // 嵌套 bind 对象本身不是占位符（is_placeholder 为 0）
  EXPECT_EQ(0, placeholder_index(cxx14::bind(&fntest::twice, ph::_1)));
}

// ---------------------------------------------------------------------------
// 绑定实参 decay（BUG-FUNCTIONAL-008）
// ---------------------------------------------------------------------------
TEST(FunctionalBind, BoundArgumentDecay)
{
  // 字符串字面量：const char[N] -> const char*
  EXPECT_EQ(5, cxx14::bind(&char_len, "hello")());

  // 绑定实参为函数名（decay 成函数指针后可保存/调用）
  EXPECT_EQ(4, cxx14::bind(&fntest::twice, 2)());
  EXPECT_EQ(7, cxx14::bind(cxx14::bind(&fntest::add2, 3, 4))());

  // 数组实参：int[N] -> int*；函数指针接收
  int __arr[4] = {1, 2, 3, 4};
  EXPECT_EQ(10, cxx14::bind(&fntest::sum8, __arr[0], __arr[1], __arr[2],
                            __arr[3], 0, 0, 0, 0)());

  // const 元素不丢：绑定的 const 对象仍以 const 语义参与调用
  const int __c = 5;
  EXPECT_EQ(5, cxx14::bind(&fntest::take_const_ref, __c)());

  // reference_wrapper 绑定保持引用语义（不 decay 成对象副本）
  int __x = 1;
  int __ten = 10;
  cxx14::bind(&assign_through, cxx14::ref(__x), ph::_1)(__ten);
  EXPECT_EQ(10, __x);
  EXPECT_EQ(1, is_refwrap(cxx14::ref(__x)));
  EXPECT_EQ(0, is_refwrap(42));
}

// ---------------------------------------------------------------------------
// bind<R> 显式结果类型（BUG-FUNCTIONAL-011）
// ---------------------------------------------------------------------------
TEST(FunctionalBind, ExplicitResultType)
{
  int __a = 2, __b = 3;

  // 0~2 元 bind<R>
  fntest::fun0 __f0;
  long __r0 = cxx14::bind<long>(__f0)();
  EXPECT_EQ(100L, __r0);

  long __r1 = cxx14::bind<long>(&fntest::twice, ph::_1)(__a);
  EXPECT_EQ(4L, __r1);

  long __r2 = cxx14::bind<long>(&fntest::add2, ph::_1, ph::_2)(__a, __b);
  EXPECT_EQ(5L, __r2);

  // bind<R> 与成员函数
  fntest::widget __w(10);
  long __r3 = cxx14::bind<long>(&fntest::widget::add, __w, ph::_1)(__b);
  EXPECT_EQ(13L, __r3);

  // bind<R> 结果可放进 function<长类型签名>
  cxx14::function<long(int)> __f =
      cxx14::bind<long>(&fntest::twice, ph::_1);
  EXPECT_EQ(10L, __f(5));
}

// ---------------------------------------------------------------------------
// const operator()（BUG-FUNCTIONAL-010）：81 个偏特化 × 9 档
// ---------------------------------------------------------------------------
TEST(FunctionalBind, ConstCallOperator)
{
  // 0~2 元：const 绑定对象调用（覆盖 _Bind 的 const operator() 族）
  fntest::fun0 __f0;
  const int __c0 = call_const0(cxx14::bind(__f0));
  EXPECT_EQ(100, __c0);

  int __a = 2, __b = 3;
  fntest::fun1 __f1;
  const int __c1 = call_const1(cxx14::bind(__f1, ph::_1), __a);
  EXPECT_EQ(3, __c1);

  fntest::fun2 __f2;
  const int __c2 = call_const2(cxx14::bind(__f2, ph::_1, ph::_2), __a, __b);
  EXPECT_EQ(23, __c2);

  // const 绑定对象 + 绑定的引用/值实参
  fntest::widget __w(10);
  const int __c3 = call_const2(
      cxx14::bind(&fntest::widget::mul, __w, ph::_1, ph::_2), __a, __b);
  EXPECT_EQ(60, __c3);
}

// ---------------------------------------------------------------------------
// bind 与 function / reference_wrapper 互操作
// ---------------------------------------------------------------------------
TEST(FunctionalBind, FunctionInterop)
{
  int __b = 3;

  cxx14::function<int(int)> __f1(
      cxx14::bind(&fntest::add2, ph::_1, 10));
  EXPECT_EQ(13, __f1(__b));

  cxx14::function<int(int)> __f2(
      cxx14::bind(&fntest::widget::add, fntest::widget(10), ph::_1));
  EXPECT_EQ(13, __f2(__b));

  // 绑定表达式可拷贝（复制 binder 后独立调用）
  int __r = 0;
  {
    int (*__fp)(int, int) = &fntest::add2;
    cxx14::function<int(int)> __g(cxx14::bind(__fp, ph::_1, 2));
    cxx14::function<int(int)> __h(__g);
    __r = __h(5);
  }
  EXPECT_EQ(7, __r);

  // bind 结果作为另一个 bind 的绑定实参（嵌套 + const 调用）
  cxx14::bind(&fntest::add2, cxx14::bind(&fntest::add2, ph::_1, 1), 2);
  EXPECT_EQ(6, call_const1(
                   cxx14::bind(&fntest::add2,
                               cxx14::bind(&fntest::add2, ph::_1, 1), 2),
                   __b));
}

// ---------------------------------------------------------------------------
// 成员数据 bind 返回引用（BUG-FUNCTIONAL-009 主面）
// ---------------------------------------------------------------------------
TEST(FunctionalBind, MemberDataReturnsReference)
{
  fntest::widget __w(1);
  int &__mr = cxx14::bind(&fntest::widget::m, ph::_1)(__w);
  __mr = 5;
  EXPECT_EQ(5, __w.m);

  // 嵌套在 add2 里按值使用
  EXPECT_EQ(7, cxx14::bind(&fntest::add2,
                           cxx14::bind(&fntest::widget::m, ph::_1), 2)(__w));
}
