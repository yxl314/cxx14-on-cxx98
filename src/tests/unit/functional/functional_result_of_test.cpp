// ===========================================================================
// src/tests/unit/functional/functional_result_of_test.cpp
//
// 契约簇：result_of 弱结果类型（C++98 口径；B 类近似边界）
// 标准依据：C++14 [meta.trans.other] result_of / [func.require] 的 INVOKE。
// 本库在 C++98 无 decltype，只能对"提供 result_type 的函数对象 + 函数/成员
// 指针类型本身"给出结果类型（TR1 口径），无 result_type 的可调用体没有
// ::type —— docs/cxx14兼容说明 的 B 类边界，不是缺陷。
//
// 公开入口：functional 聚合头暴露的 owner 内部契约
//   cxx14::functional_contract::result_of / _Weak_has
//   （非 std 公开名，但文档化为跨模块内部契约，见 functional.hpp）。
//
// 用法口径：result_of<F(Args...)> 中 F 是"可调用体类型"、Args 是实参类型；
// 对函数/成员指针这类 F，签名形式用下方 make_sig 辅助构造。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include "functional_test_util.hpp"

namespace fc = cxx14::functional_contract;

namespace
{

// result_of<F(A...)> 的签名构造器：返回"返回 F、接收 A... 的函数类型"。
template <typename _F>
struct make_sig0
{
  typedef _F type();
};

template <typename _F, typename _A1>
struct make_sig1
{
  typedef _F type(_A1);
};

// 检测 result_of<...>::type 是否存在（SFINAE 友好探测）。
template <typename _Tp>
struct has_type
{
  template <typename _U>
  static char __test(typename _U::type *);

  template <typename _U>
  static char (&__test(...))[2];

  /* 老 g++4.4：类模板内匿名枚举传给 EXPECT_TRUE/EXPECT_FALSE 会被 gtest 的
   * 隐式转换探测误禁用；改用 static const bool 编译期常量（头内 out-of-line
   * 定义，模板实例化弱符号不重复）。 */
  static const bool value = sizeof(__test<_Tp>(0)) == 1;
};

template <typename _Tp>
const bool has_type<_Tp>::value;

struct with_result0
{
  typedef long result_type;
  long operator()() const { return 1; }
};

struct with_result1
{
  typedef long result_type;
  long operator()(int) const { return 2; }
};

struct with_result8
{
  typedef long result_type;
  long operator()(int, int, int, int, int, int, int, int) const { return 8; }
};

} // namespace

// ---------------------------------------------------------------------------
// 有 result_type 的函数对象：0~8 元签名
// ---------------------------------------------------------------------------
TEST(FunctionalResultOf, WeakResultTypeFromFunctor)
{
  EXPECT_TRUE((cxx14::is_same<fc::result_of<with_result0()>::type,
                              long>::value));
  EXPECT_TRUE((cxx14::is_same<fc::result_of<with_result1(int)>::type,
                              long>::value));
  EXPECT_TRUE(
      (cxx14::is_same<
          fc::result_of<with_result8(int, int, int, int, int, int, int,
                                              int)>::type,
          long>::value));

  // 实参类型不影响结果类型（弱结果类型只看可调用体）
  EXPECT_TRUE(
      (cxx14::is_same<fc::result_of<with_result1(double)>::type,
                      long>::value));

  // 库内函数对象同样带 result_type
  EXPECT_TRUE(
      (cxx14::is_same<fc::result_of<cxx14::less<int>(int, int)>::type,
                      bool>::value));
}

// ---------------------------------------------------------------------------
// 函数指针 / 成员函数指针：结果类型由类型本身给出（经签名构造器表达）
// ---------------------------------------------------------------------------
TEST(FunctionalResultOf, FromFunctionAndMemberPointerTypes)
{
  typedef int (*int_fn1)(int);
  typedef make_sig1<int_fn1, int>::type fn1_sig;
  EXPECT_TRUE((cxx14::is_same<fc::result_of<fn1_sig>::type,
                              int>::value));

  typedef void (*void_fn2)(int, int);
  typedef make_sig1<void_fn2, int>::type fn2_sig;
  EXPECT_TRUE((cxx14::is_same<fc::result_of<fn2_sig>::type,
                              void>::value));

  // 成员函数指针（cv 形态 + 0/1/2 元）
  typedef int (fntest::widget::*mf_const1)(int) const;
  typedef make_sig1<mf_const1, fntest::widget &>::type mf_sig1;
  EXPECT_TRUE(
      (cxx14::is_same<fc::result_of<mf_sig1>::type, int>::value));

  typedef int (fntest::widget::*mf0)();
  typedef make_sig1<mf0, fntest::widget &>::type mf_sig0;
  EXPECT_TRUE(
      (cxx14::is_same<fc::result_of<mf_sig0>::type, int>::value));

  typedef int (fntest::widget::*mf2)(int, int);
  typedef make_sig1<mf2, fntest::widget &>::type mf_sig2;
  EXPECT_TRUE(
      (cxx14::is_same<fc::result_of<mf_sig2>::type, int>::value));

  typedef int (fntest::cv_holder::*mf_vol)(int) volatile;
  typedef make_sig1<mf_vol, fntest::cv_holder &>::type mf_sig_v;
  EXPECT_TRUE(
      (cxx14::is_same<fc::result_of<mf_sig_v>::type, int>::value));

  // 注：成员数据指针没有 _Weak_result_type 特化（TR1 口径只覆盖函数/成员函数
  // 指针），其 R& 结果类型由 mem_fn 包装后的 traits 提供（见 mem_fn 测试与
  // BUG-FUNCTIONAL-009 回归）——文档化 B 类边界。
}

// ---------------------------------------------------------------------------
// 无 result_type 的可调用体：没有 ::type（B 类边界，SFINAE 友好）
// ---------------------------------------------------------------------------
TEST(FunctionalResultOf, NoResultTypeMeansNoType)
{
  typedef fc::result_of<fntest::noresult1(int)> nores1;
  typedef fc::result_of<fntest::noresult2(int, int)> nores2;
  EXPECT_FALSE(has_type<nores1>::value);
  EXPECT_FALSE(has_type<nores2>::value);

  // 有 result_type 的则存在
  EXPECT_TRUE(has_type<fc::result_of<fntest::fun1(int)> >::value);

  // _Weak_has：弱结果类型存在性判定（future/async 等内部契约使用）
  EXPECT_TRUE((fc::_Weak_has<fntest::fun1>::value));
  EXPECT_FALSE((fc::_Weak_has<fntest::noresult1>::value));
  EXPECT_TRUE((fc::_Weak_has<int (*)(int)>::value));
  // 成员数据指针（PMD）的弱结果类型：C++14 [func.require] INVOKE 语义为 _Res&
  // （A-009/A-010 修复；std::result_of<PMD(Obj*)> 同为 int&）。
  EXPECT_TRUE((fc::_Weak_has<int fntest::widget::*>::value));
  // 注：结果类型是引用 int&，has_type 探针（`typename U::type *`）对引用类型
  // 天然不可用，故直接断言类型恒等。
  typedef fc::result_of<int fntest::widget::*(fntest::widget *)> pmd_result;
  EXPECT_TRUE((cxx14::is_same<pmd_result::type, int &>::value));
}

// ---------------------------------------------------------------------------
// result_of 与 bind/mem_fn 的组合（bind 结果类型是弱结果类型）
// ---------------------------------------------------------------------------
TEST(FunctionalResultOf, BoundAndMemFnResultTypes)
{
  namespace ph = cxx14::placeholders;
  // 用值语义断言：绑定对象调用返回引用（直接可写回对象）
  fntest::widget __w(1);
  cxx14::bind(&fntest::widget::m, ph::_1)(__w) = 5;
  EXPECT_EQ(5, __w.m);

  // mem_fn 结果对象与 C++14 std::mem_fn 一致：不暴露 result_type
  // （无 ::type 是 B 类边界，不构成 result_of 的弱结果类型）。
}
