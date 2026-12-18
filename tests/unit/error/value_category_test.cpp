// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// error 单元测试 · 左右值调用 / ref 边界（1.1.2 属性轮：ref 限定）
//
// 契约行：4/5/7（exception_ptr 与安全 bool、空值语义）、15/16（nested_exception、
// throw_with_nested / rethrow_if_nested）、22（error_code）、23（error_condition）、
// 26（system_error）。
//
// 覆盖维度（接口属性审查范围 §2.2 / §2.12 / §3）：
//   1. **右值（临时）对象**上的全部观察者与非 const 成员调用：error_code /
//      error_condition / exception_ptr / system_error 无 ref-qualifier，与 C++14
//      std 一致——右值可调用全部 const 成员，也可调用无 ref 限定的修改成员；
//   2. ref 边界：临时对象只能绑定 const 左值引用（右值/非 const 左值引用绑定
//      在编译期被拒绝），与 std 同一语言规则；
//   3. 右值实参传给按值形参（rethrow_exception / make_exception_ptr /
//      throw_with_nested 的 const& 形参）的可用性；
//   4. 右值异常对象与左值异常对象的 throw_with_nested 可观察行为一致
//      （C++14 std 的 `_Tp&&` 转发对可拷贝类型与 `const _Tp&` 同为拷贝，契约 #15
//      的签名 B 边界见 docs/验证/1.1.2/error.md）。
//
// 纯 C++98：C++98 的“右值”即临时量/字面量产生的 prvalue；不拼写 `T&&`。
// ref-qualified 成员：C++14 std 的 error 族**没有任何** ref-qualified 成员，
// cxx14 同（本测试以“右值可调用全部成员”锁定该边界，若将来误加 `&&` 限定会
// 在此编译失败）。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>

#include <exception>
#include <stdexcept>
#include <string>
#include <typeinfo>

#include "unit/error/support_error_categories.hpp"

namespace
{

// 可拷贝的普通异常类型：左右值 throw_with_nested / make_exception_ptr 对拍。
class value_category_error : public std::runtime_error
{
 public:
  explicit value_category_error(const char *__what)
    : std::runtime_error(__what)
  {
  }
};

// 左值引用绑定探针：T() 是 prvalue（纯右值），非 const 左值引用不得绑定；
// *(T*)0 是左值，可绑定。distinguish_const_ref 检验 const& 两侧都可绑定。
template <typename T>
struct reference_binding_probe
{
  template <typename U>
  static char test_lvalue(U &);

  template <typename U>
  static char (&test_lvalue(...))[2];

  template <typename U>
  static char test_const(U const &);

  template <typename U>
  static char (&test_const(...))[2];

  enum
  {
    lvalue_to_nonconst_ref = (sizeof(test_lvalue<T>(*(T *)0)) == 1 ? 1 : 0),
    rvalue_to_nonconst_ref = (sizeof(test_lvalue<T>(T())) == 1 ? 1 : 0),
    lvalue_to_const_ref = (sizeof(test_const<T>(*(T *)0)) == 1 ? 1 : 0),
    rvalue_to_const_ref = (sizeof(test_const<T>(T())) == 1 ? 1 : 0)
  };
};

typedef reference_binding_probe<cxx14::error_code> error_code_binding;
typedef reference_binding_probe<cxx14::error_condition> error_condition_binding;
typedef reference_binding_probe<cxx14::exception_ptr> exception_ptr_binding;
typedef reference_binding_probe<cxx14::system_error> system_error_binding;

} // namespace

// CONTRACT: error:22
TEST(ErrorValueCategory, RvalueErrorCodeObservers)
{
  const cxx14::error_category &category = cxx14_test_error::alternate_category();

  // 临时 error_code 上的全部 const 观察者。
  EXPECT_EQ(5, cxx14::error_code(5, category).value());
  EXPECT_TRUE(&cxx14::error_code(5, category).category() == &category);
  EXPECT_EQ("alternate:5", cxx14::error_code(5, category).message());
  EXPECT_EQ(5, cxx14::error_code(5, category).default_error_condition().value());

  // 右值上的安全 bool 上下文。
  EXPECT_TRUE(static_cast<bool>(cxx14::error_code(5, category)));
  EXPECT_FALSE(static_cast<bool>(cxx14::error_code()));
  EXPECT_FALSE(!cxx14::error_code(5, category));
  EXPECT_TRUE(!cxx14::error_code());

  // 右值参与比较（同一类别：先类别后值）。
  EXPECT_TRUE(cxx14::error_code(5, category) == cxx14::error_code(5, category));
  EXPECT_FALSE(cxx14::error_code(5, category) != cxx14::error_code(5, category));
  EXPECT_FALSE(cxx14::error_code(5, category) == cxx14::error_code(6, category));
  EXPECT_TRUE(cxx14::error_code(5, category) < cxx14::error_code(6, category));

  // 无 ref-qualifier 的修改成员在右值上可调用（与 std 一致）。
  cxx14::error_code().clear();
  cxx14::error_code(1, category).assign(7, category);
  cxx14::error_code assigned;
  cxx14::error_code(1, category) = assigned;
  EXPECT_EQ(0, assigned.value());
}

// CONTRACT: error:23
TEST(ErrorValueCategory, RvalueErrorConditionObservers)
{
  const cxx14::error_category &category = cxx14_test_error::alternate_category();

  EXPECT_EQ(7, cxx14::error_condition(7, category).value());
  EXPECT_TRUE(&cxx14::error_condition(7, category).category() == &category);
  EXPECT_EQ("alternate:7", cxx14::error_condition(7, category).message());
  EXPECT_TRUE(static_cast<bool>(cxx14::error_condition(7, category)));
  EXPECT_FALSE(static_cast<bool>(cxx14::error_condition()));
  EXPECT_TRUE(!cxx14::error_condition());
  EXPECT_TRUE(cxx14::error_condition(7, category)
              == cxx14::error_condition(7, category));
  EXPECT_TRUE(cxx14::error_condition(7, category)
              != cxx14::error_condition(8, category));

  cxx14::error_condition().clear();
  cxx14::error_condition(1, category).assign(9, category);
}

// CONTRACT: error:4
// CONTRACT: error:5
// CONTRACT: error:7
TEST(ErrorValueCategory, RvalueExceptionPtrSafeBoolAndComparisons)
{
  // 临时 exception_ptr 的安全 bool / operator! / 比较 / 空值比较。
  EXPECT_TRUE(static_cast<bool>(cxx14::make_exception_ptr(11)));
  EXPECT_FALSE(static_cast<bool>(cxx14::exception_ptr()));
  EXPECT_TRUE(!cxx14::exception_ptr());
  EXPECT_FALSE(!cxx14::make_exception_ptr(11));
  EXPECT_TRUE(cxx14::make_exception_ptr(11) != cxx14::exception_ptr());
  EXPECT_TRUE(cxx14::exception_ptr() == cxx14::exception_ptr());
  EXPECT_TRUE(cxx14::exception_ptr() == 0);
  EXPECT_TRUE(0 == cxx14::exception_ptr());
  EXPECT_FALSE(cxx14::exception_ptr() != 0);

  // 右值实参传按值形参：rethrow_exception(rvalue) 立即重抛。
  int caught = 0;
  try
    {
      cxx14::rethrow_exception(cxx14::make_exception_ptr(12));
    }
  catch (int value)
    {
      caught = value;
    }
  EXPECT_EQ(12, caught);

  // 右值拷贝构造 / 临时量绑定 const 左值引用（生命周期延长）。
  cxx14::exception_ptr copied(cxx14::make_exception_ptr(13));
  EXPECT_TRUE(static_cast<bool>(copied));
  const cxx14::exception_ptr &bound = cxx14::make_exception_ptr(14);
  EXPECT_TRUE(static_cast<bool>(bound));
}

// CONTRACT: error:26
TEST(ErrorValueCategory, RvalueSystemErrorObservers)
{
  const cxx14::error_category &category = cxx14_test_error::alternate_category();

  // 临时 system_error 的 code()/what()：code() 返回 const&，在完整表达式内取副本。
  const cxx14::error_code code =
      cxx14::system_error(cxx14::error_code(3, category)).code();
  EXPECT_EQ(3, code.value());
  EXPECT_TRUE(&code.category() == &category);

  const std::string what =
      cxx14::system_error(cxx14::error_code(3, category)).what();
  EXPECT_FALSE(what.empty());
  EXPECT_TRUE(what.find("alternate:3") != std::string::npos);

  // const std::exception& 绑定右值 system_error（生命周期延长）。
  const std::exception &base = cxx14::system_error(cxx14::error_code(4, category));
  EXPECT_TRUE(base.what() != 0);
}

// CONTRACT: error:22
// CONTRACT: error:23
TEST(ErrorValueCategory, RefBindingBoundaries)
{
  // 临时对象（prvalue）只能绑定 const 左值引用；非 const 左值引用在语言层面
  // 不得绑定（与 std 同一规则；若库中误加非 const 左值引用形参也不会改变此判定）。
  EXPECT_TRUE((bool)(error_code_binding::lvalue_to_nonconst_ref));
  EXPECT_FALSE((bool)(error_code_binding::rvalue_to_nonconst_ref));
  EXPECT_TRUE((bool)(error_code_binding::rvalue_to_const_ref));

  EXPECT_TRUE((bool)(error_condition_binding::lvalue_to_nonconst_ref));
  EXPECT_FALSE((bool)(error_condition_binding::rvalue_to_nonconst_ref));
  EXPECT_TRUE((bool)(error_condition_binding::rvalue_to_const_ref));

  EXPECT_TRUE((bool)(exception_ptr_binding::lvalue_to_nonconst_ref));
  EXPECT_FALSE((bool)(exception_ptr_binding::rvalue_to_nonconst_ref));
  EXPECT_TRUE((bool)(exception_ptr_binding::rvalue_to_const_ref));

  EXPECT_TRUE((bool)(system_error_binding::lvalue_to_nonconst_ref));
  EXPECT_FALSE((bool)(system_error_binding::rvalue_to_nonconst_ref));
  EXPECT_TRUE((bool)(system_error_binding::rvalue_to_const_ref));

  // 右值/纯右值实参按值传参与 const& 形参均可用（error_category& 观察者）。
  const cxx14::error_category &category = cxx14_test_error::alternate_category();
  EXPECT_TRUE(category.equivalent(5, cxx14::error_condition(5, category)));
  EXPECT_TRUE(category.equivalent(cxx14::error_code(5, category), 5));
}

// CONTRACT: error:15
// CONTRACT: error:16
TEST(ErrorValueCategory, ThrowWithNestedRvalueParity)
{
  // 左值路径：catch 内以左值 throw_with_nested，嵌套指针指向被处理的异常。
  bool lvalue_wrapped = false;
  try
    {
      try
        {
          throw value_category_error("outer-lvalue");
        }
      catch (const value_category_error &outer)
        {
          const value_category_error wrapped_value("inner-lvalue");
          try
            {
              cxx14::throw_with_nested(wrapped_value);
            }
          catch (const value_category_error &inner)
            {
              lvalue_wrapped = true;
              const cxx14::nested_exception *nested =
                  dynamic_cast<const cxx14::nested_exception *>(&inner);
              EXPECT_TRUE(nested != 0);
              if (nested != 0)
                {
                  EXPECT_TRUE(static_cast<bool>(nested->nested_ptr()));
                }
            }
          (void)outer;
        }
    }
  catch (...)
    {
      ADD_FAILURE() << "unexpected outer catch (lvalue)";
    }
  EXPECT_TRUE(lvalue_wrapped);

  // 右值路径：临时异常对象作为 throw_with_nested 的 const& 实参
  // （C++14 std 的 _Tp&& 对可拷贝类型同样拷贝，行为应一致）。
  bool rvalue_wrapped = false;
  try
    {
      try
        {
          throw value_category_error("outer-rvalue");
        }
      catch (const value_category_error &outer)
        {
          try
            {
              cxx14::throw_with_nested(value_category_error("inner-rvalue"));
            }
          catch (const value_category_error &inner)
            {
              rvalue_wrapped = true;
              const cxx14::nested_exception *nested =
                  dynamic_cast<const cxx14::nested_exception *>(&inner);
              EXPECT_TRUE(nested != 0);
              if (nested != 0)
                {
                  EXPECT_TRUE(static_cast<bool>(nested->nested_ptr()));
                }
            }
          (void)outer;
        }
    }
  catch (...)
    {
      ADD_FAILURE() << "unexpected outer catch (rvalue)";
    }
  EXPECT_TRUE(rvalue_wrapped);

  // 右值实参传 rethrow_if_nested 的 const& 形参：非 nested 动态类型无效果。
  cxx14::rethrow_if_nested(value_category_error("plain-rvalue"));
  cxx14::rethrow_if_nested(cxx14::make_error_code(cxx14::errc::invalid_argument));
  SUCCEED();
}

// CONTRACT: error:15
TEST(ErrorValueCategory, MakeExceptionPtrRvalueAndLvalue)
{
  // 右值实参（临时异常对象）→ 按值形参拷贝 → 重抛后类型/文本保持。
  int caught_rvalue = 0;
  try
    {
      cxx14::rethrow_exception(cxx14::make_exception_ptr(21));
    }
  catch (int value)
    {
      caught_rvalue = value;
    }
  EXPECT_EQ(21, caught_rvalue);

  std::string caught_text;
  try
    {
      cxx14::rethrow_exception(
          cxx14::make_exception_ptr(value_category_error("rvalue-object")));
    }
  catch (const value_category_error &error)
    {
      caught_text = error.what();
    }
  EXPECT_EQ("rvalue-object", caught_text);

  // 左值实参同样可用（按值拷贝语义）。
  value_category_error lvalue("lvalue-object");
  try
    {
      cxx14::rethrow_exception(cxx14::make_exception_ptr(lvalue));
    }
  catch (const value_category_error &error)
    {
      caught_text = error.what();
    }
  EXPECT_EQ("lvalue-object", caught_text);
}
