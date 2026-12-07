/* ===========================================================================
 * cxx14::result_of 公开面契约（v8.1 P0：未来改进清单 #2）
 *
 * 背景：CXX14 参考项目吸收评估 + 未来改进清单 v8.1 P0。此前 result_of 只在
 * 内部契约 `cxx14::functional_contract::result_of` 暴露，公开名缺失；本轮把
 * C++14 标准名 `cxx14::result_of` 提升为公开 API（TR1 弱结果类型口径）。
 *
 * 契约（docs/test-contract/functional.md #53，B 类）：
 *   * `cxx14::result_of<F(Args...)>::type` 与内部契约同型；
 *   * 函数/函数指针/成员函数指针：由类型本身推导结果；
 *   * 成员数据指针（PMD）：C++14 INVOKE 语义给 `_Res&`；
 *   * reference_wrapper<T>：委托底层 T 的弱结果类型；
 *   * 无 result_type 的类函数对象：没有 `::type`（SFINAE 干净失败，可探测）；
 *   * C++98 无 alias template → 不提供 `result_of_t`（C 类，负向用例固化）。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

namespace
{

// 弱结果类型：提供 result_type 的类函数对象。
struct FunctorWithResultType
{
  typedef long result_type;
  long operator()(int) const { return 0; }
};

// 无 result_type 的类函数对象：result_of 必须干净地没有 ::type。
struct FunctorWithoutResultType
{
  int operator()(int) const { return 0; }
};

// `::type` 存在性探测（C++98 SFINAE）。
template <typename _Tp>
struct has_nested_type
{
  template <typename _Up>
  static char _S_test(typename _Up::type *);

  template <typename _Up>
  static char (&_S_test(...))[2];

  // 类内 static const bool 在 gtest 断言里会被 odr-use，必须补类外定义
  // （-O0 下缺定义会链接失败）；也不能换成 enum：g++ 4.4.7 下
  // gtest 的 explicit AssertionResult(bool) 不接受匿名枚举隐式转换。
  static const bool value = sizeof(_S_test<_Tp>(0)) == 1;
};

template <typename _Tp>
const bool has_nested_type<_Tp>::value;

struct SampleClass
{
  long _M_member_value;
  long _M_member_function(int) const;
};

} // namespace

TEST(ResultOfPublic, FunctionObjectUsesWeakResultType)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::result_of<FunctorWithResultType(int)>::type,
                              long>::value));
  // TR1 弱结果类型口径：实参类型不参与推导（与 std 的表达式推导不同）。
  EXPECT_TRUE((cxx14::is_same<cxx14::result_of<FunctorWithResultType()>::type,
                              long>::value));
}

TEST(ResultOfPublic, FunctionPointerAndMemberPointer)
{
  typedef long (*__fn_ptr)(int);
  typedef long (SampleClass::*__pmf)(int) const;
  typedef long SampleClass::*__pmd;

  EXPECT_TRUE((cxx14::is_same<cxx14::result_of<__fn_ptr(int)>::type,
                              long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::result_of<__pmf(int)>::type,
                              long>::value));
  // C++14 INVOKE 语义：成员数据指针的结果是 `_Res&`。
  EXPECT_TRUE((cxx14::is_same<cxx14::result_of<__pmd(SampleClass *)>::type,
                              long &>::value));
}

TEST(ResultOfPublic, ReferenceWrapperDelegatesToUnderlyingFunctor)
{
  EXPECT_TRUE(
      (cxx14::is_same<
          cxx14::result_of<cxx14::reference_wrapper<FunctorWithResultType>(
              int)>::type,
          long>::value));
}

TEST(ResultOfPublic, NoResultTypeMeansNoNestedType)
{
  EXPECT_FALSE(
      has_nested_type<cxx14::result_of<FunctorWithoutResultType(int)> >::value);
  // 有 result_type 的对照：必须真有 ::type（防探针恒假造成的假绿）。
  EXPECT_TRUE(
      has_nested_type<cxx14::result_of<FunctorWithResultType(int)> >::value);
}

TEST(ResultOfPublic, MatchesInternalContractAlias)
{
  // 公开名与内部契约是同一实体（using 绑定，不复制实现）。
  EXPECT_TRUE(
      (cxx14::is_same<
          cxx14::result_of<FunctorWithResultType(int)>::type,
          cxx14::functional_contract::result_of<
              FunctorWithResultType(int)>::type>::value));
}
